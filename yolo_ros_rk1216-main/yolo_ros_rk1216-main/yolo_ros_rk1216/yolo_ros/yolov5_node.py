#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
YOLOv5 + QR 一体化节点
功能：
1. YOLO 20 ms 持续跑
2. 特殊二维码仅触发一次外部脚本，不中断 YOLO
3. 普通二维码“同内容终身只停一次”，内存集合与 qr_codes/*.txt 实时双向同步（watchdog）
ros2 run yolo_ros yolov5_qr_node
"""
import rclpy
from rclpy.node import Node
from rcl_interfaces.msg import ParameterDescriptor
from sensor_msgs.msg import Image
from vision_msgs.msg import Detection2DArray, Detection2D, ObjectHypothesisWithPose
from std_msgs.msg import String
from cv_bridge import CvBridge
import cv2, time, os, uuid, subprocess, signal, numpy as np, sys
from pyzbar import pyzbar
from ament_index_python.packages import get_package_share_directory
from .yolov5_rknn import YOLOv5RKNN, CLASSES

# --------------- watchdog 实时同步 ---------------
from watchdog.observers import Observer
from watchdog.events import FileSystemEventHandler

# --------------- 目录事件处理器 ---------------
class QrTxtHandler(FileSystemEventHandler):
    def __init__(self, node):
        super().__init__()
        self.node = node

    def on_created(self, event):
        if event.src_path.endswith('.txt'):
            self._sync_one(event.src_path, add=True)

    def on_deleted(self, event):
        if event.src_path.endswith('.txt'):
            self._sync_one(event.src_path, add=False)

    def on_modified(self, event):
        if event.src_path.endswith('.txt'):
            self._sync_one(event.src_path, add=True)

    def _sync_one(self, path, add: bool):
        try:
            content = open(path, 'r', encoding='utf-8').read().strip()
            if add:
                self.node.seen_qr_content.add(content)
                self.node.get_logger().debug(f'watchdog add {os.path.basename(path)}')
            else:
                self.node.seen_qr_content.discard(content)
                self.node.get_logger().debug(f'watchdog del {os.path.basename(path)}')
        except Exception as e:
            self.node.get_logger().warn(f'watchdog sync fail {path}: {e}')

# --------------- 节点主体 ---------------
class YoloQRNode(Node):
    def __init__(self):
        super().__init__('yolov5_qr_node')

        # ------------ 参数 ------------
        self.declare_parameter('camera_id', 0)
        self.declare_parameter('model_path', 'best.rknn')
        self.declare_parameter(
            'special_qr_content',
            '123',
            descriptor=ParameterDescriptor(
                type=rclpy.Parameter.Type.STRING.value))
        self.declare_parameter('turn_script_path', '')
        self.declare_parameter('qr_interval', 1.0)
        self.declare_parameter('qr_physical_width', 0.1)
        self.declare_parameter('qr_stop_distance', 0.8)
        self.declare_parameter('conf_threshold', 0.1)
        self.declare_parameter('visualization', True)
        self.declare_parameter('qr_code_folder', 'qr_codes')

        camera_id          = self.get_parameter('camera_id').value
        model_file         = self.get_parameter('model_path').value
        self.special       = str(self.get_parameter('special_qr_content').value).strip()
        self.turn_py       = (self.get_parameter('turn_script_path').value or
                              os.path.join(get_package_share_directory('yolo_ros'),
                                           'scripts/read_text.py'))
        self.qr_interval   = self.get_parameter('qr_interval').value
        self.qr_width      = self.get_parameter('qr_physical_width').value
        self.qr_dist_th    = self.get_parameter('qr_stop_distance').value
        self.conf_th       = self.get_parameter('conf_threshold').value
        self.vis           = self.get_parameter('visualization').value
        self.qr_dir        = self.get_parameter('qr_code_folder').value
        os.makedirs(self.qr_dir, exist_ok=True)

        # ------------ 模型 ------------
        pkg = get_package_share_directory('yolo_ros')
        model_path = os.path.join(pkg, model_file)
        if not os.path.isfile(model_path):
            raise FileNotFoundError(model_path)
        self.model_path = model_path
        self.detector = YOLOv5RKNN(self.model_path)

        # ------------ 摄像头 ----------
        self.cap = cv2.VideoCapture(camera_id)
        if not self.cap.isOpened():
            self.get_logger().warn(f'failed to open camera {camera_id}, trying to auto-detect...')
            for i in range(10):
                if i == camera_id: continue
                cap = cv2.VideoCapture(i)
                if cap.isOpened():
                    self.get_logger().warn(f'found available camera at index {i}')
                    self.cap = cap
                    break
        
        if not self.cap.isOpened():
            raise RuntimeError('cannot open camera')
        self.bridge = CvBridge()

        # ------------ 发布 ------------
        self.pub_vis = self.create_publisher(Image, '/yolov5/detection_image', 10)
        self.pub_det = self.create_publisher(Detection2DArray, '/detections', 10)
        self.pub_cmd = self.create_publisher(String, '/command', 10)

        # ------------ 状态 ------------
        self.last_qr_t      = 0
        self.stop_t0        = None
        self.vehicle_stopped= False
        self.saved_set      = set()
        self.qr_seen        = set()
        self.cam_err_counter= 0
        self.child_list     = []
        self.special_launched = False

        # ------------ 内存+磁盘实时同步 ------------
        self.seen_qr_content = set()
        self._load_seen_qr_content()
        self._observer = Observer()
        self._observer.schedule(QrTxtHandler(self), self.qr_dir, recursive=False)
        self._observer.start()

        # ------------ 信号 ------------
        signal.signal(signal.SIGINT,  lambda *_: rclpy.shutdown())
        signal.signal(signal.SIGTERM, lambda *_: rclpy.shutdown())

        # ------------ 定时器 ------------
        self.timer = self.create_timer(0.02, self.callback)
        self.get_logger().warn(f'[CFG] special_qr="turn_left/right/back"  script="internal scripts"')

    # ------------ 启动时一次性加载历史 ------------
    def _load_seen_qr_content(self):
        self.seen_qr_content.clear()
        if not os.path.isdir(self.qr_dir):
            return
        for fn in os.listdir(self.qr_dir):
            if fn.endswith('.txt'):
                try:
                    with open(os.path.join(self.qr_dir, fn), 'r', encoding='utf-8') as f:
                        self.seen_qr_content.add(f.read().strip())
                except Exception as e:
                    self.get_logger().warn(f'load qr txt fail {fn}: {e}')
        self.get_logger().info(f'loaded {len(self.seen_qr_content)} historical qr contents')

    # ------------ 主循环 ------------
    def callback(self):
        ret, frame = self.cap.read()
        if not ret or not self.cap.isOpened():
            self.cam_err_counter += 1
            if self.cam_err_counter % 50 == 0:
                self.get_logger().warn('camera read fail (%d)', self.cam_err_counter)
            self._reconnect_camera()
            return
        self.cam_err_counter = 0

        # 1. 统一解码，避免重复计算
        qr_objects = pyzbar.decode(frame)

        special_hit, frame = self._check_special_qr_v2(frame, qr_objects)
        
        # 始终检查子进程状态，以便及时恢复控制权
        if self.child_list:
            self._reap_zombie()

        boxes, classes, scores = self.detector.infer(frame)
        cow_detected = self._cow_detected(classes, scores)
        self._qr_logic_v2(qr_objects, cow_detected)

        if self.vehicle_stopped and time.time() - self.stop_t0 >= 5:
            self.pub_cmd.publish(String(data='RESUME'))
            self.get_logger().info('5 s stop end → RESUME', throttle_duration_sec=1)
            self.vehicle_stopped = False

        if boxes is not None:
            for b, c, s in zip(boxes, classes, scores):
                if s < self.conf_th:
                    continue
                cv2.rectangle(frame, (int(b[0]), int(b[1])), (int(b[2]), int(b[3])),
                              (0, 255, 0), 2)
                cv2.putText(frame, f'{CLASSES[c]} {s:.2f}',
                            (int(b[0]), int(b[1]) - 4),
                            cv2.FONT_HERSHEY_SIMPLEX, 0.6, (0, 0, 255), 2)

        self.pub_vis.publish(self.bridge.cv2_to_imgmsg(frame, 'bgr8'))
        if self.vis:
            cv2.imshow('YOLOv5+QR', frame)
            cv2.waitKey(1)

    # ------------ 特殊二维码 ------------
    def _check_special_qr_v2(self, frame, qr_objects):
        # 定义特殊二维码及其对应的脚本
        special_cmds = {
            'turn_left': 'turn_left.py',
            'turn_right': 'turn_right.py',
            'turn_back': 'turn_back.py'
        }

        for obj in qr_objects:
            try:
                data = obj.data.decode('utf-8').strip()
            except Exception as e:
                self.get_logger().warn('qr decode err: %s' % e, throttle_duration_sec=1)
                continue
            pts = obj.polygon
            if len(pts) >= 4:
                pts = [(p.x, p.y) for p in pts]
                cv2.polylines(frame, [np.array(pts, np.int32)], True, (255, 0, 0), 2)
            cv2.putText(frame, data,
                        (obj.rect.left, obj.rect.top - 6),
                        cv2.FONT_HERSHEY_SIMPLEX, 0.7, (255, 0, 0), 2)
            
            if data in special_cmds:
                cv2.putText(frame, f'MATCH-{data}', (50, 80),
                            cv2.FONT_HERSHEY_SIMPLEX, 2, (0, 0, 255), 4)
                
                # 检查是否有脚本正在运行
                if not self.child_list:
                    script_name = special_cmds[data]
                    # 假设脚本在当前文件同一目录下
                    script_path = os.path.join(os.path.dirname(__file__), script_name)
                    
                    if os.path.exists(script_path):
                        self.get_logger().info(f'[MATCH] launch {script_name} & stop YOLO for one-shot',
                                             )

                        # 使用当前解释器启动脚本（兼容 Windows/Unix）
                        try:
                            p = subprocess.Popen([sys.executable, script_path])
                        except Exception as e:
                            self.get_logger().error(f'failed to launch script {script_path}: {e}')
                            return True, frame

                        # 记录已执行的特殊二维码，防止重复触发
                        self.special_launched = True

                        # 清理并中断 YOLO 主循环（一次性触发后退出节点）
                        try:
                            if hasattr(self, '_observer'):
                                self._observer.stop()
                                self._observer.join()
                        except Exception:
                            pass
                        try:
                            if self.cap is not None:
                                self.cap.release()
                        except Exception:
                            pass
                        try:
                            cv2.destroyAllWindows()
                        except Exception:
                            pass

                        # 向下游发送 STOP 命令以示意
                        try:
                            self.pub_cmd.publish(String(data='STOP'))
                        except Exception:
                            pass

                        # 终止 rclpy，结束节点（外部脚本仍在运行）
                        rclpy.shutdown()
                    else:
                        self.get_logger().error(f'Script not found: {script_path}')
                return True, frame
        return False, frame

    def _cow_detected(self, classes, scores):
        if classes is None or scores is None:
            return False
        for idx, score in zip(classes, scores):
            if score < self.conf_th:
                continue
            if int(idx) < len(CLASSES) and CLASSES[int(idx)] == 'cow':
                return True
        return False

    # ------------ 普通二维码：同内容终身只停一次 ------------
    def _qr_logic_v2(self, qr_objects, cow_detected):
        if not cow_detected:
            return
        # 移除时间间隔检查，实现实时响应
        # if time.time() - self.last_qr_t < self.qr_interval:
        #     return
        # self.last_qr_t = time.time()
        
        special_keys = ['turn_left', 'turn_right', 'turn_back']

        for obj in qr_objects:
            try:
                data = obj.data.decode('utf-8').strip()
            except Exception as e:
                self.get_logger().warn('qr decode err: %s' % e, throttle_duration_sec=1)
                continue
            if data in special_keys:
                continue
            # 内存集合判断
            if data in self.seen_qr_content:
                continue
            self.seen_qr_content.add(data)
            self.save_qr(data)
            self.pub_cmd.publish(String(data='STOP'))
            self.vehicle_stopped = True
            self.stop_t0 = time.time()
            self.get_logger().info('new qr → STOP 5 s (%s)' % data, throttle_duration_sec=1)

    # ------------ 落盘 ------------
    def save_qr(self, data):
        fname = f'{time.strftime("%Y-%m-%d_%H-%M-%S")}_{uuid.uuid4().hex[:4]}.txt'
        with open(os.path.join(self.qr_dir, fname), 'w', encoding='utf-8') as f:
            f.write(data)
        # watchdog 会捕获创建事件并同步内存，这里不再手动 add
        self.get_logger().info('saved qr → %s' % fname, throttle_duration_sec=1)

    # ------------ 摄像头重连 ------------
    def _reconnect_camera(self):
        self.cap.release()
        for k in range(50):
            self.cap = cv2.VideoCapture(int(self.get_parameter('camera_id').value))
            if self.cap.isOpened():
                self.get_logger().warn('camera reconnected')
                return
            time.sleep(0.1)
        self.get_logger().fatal('camera dead, shutdown node')
        rclpy.shutdown()

    # ------------ 僵尸收割 ------------
    def _reap_zombie(self):
        for p in list(self.child_list):
            if p.poll() is not None:
                self.child_list.remove(p)

    # ------------ 清理 ------------
    def __del__(self):
        if hasattr(self, '_observer'):
            self._observer.stop()
            self._observer.join()
        if self.cap is not None:
            self.cap.release()
        cv2.destroyAllWindows()


# --------------- main ---------------
def main(args=None):
    rclpy.init(args=args)
    node = YoloQRNode()
    try:
        rclpy.spin(node)
    except KeyboardInterrupt:
        pass
    finally:
        node.destroy_node()
        rclpy.shutdown()


if __name__ == '__main__':
    main()
