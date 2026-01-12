#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import rclpy
from rclpy.node import Node
from yhs_can_interfaces.msg import CtrlCmd
from std_msgs.msg import String

class DealCmdNode(Node):
    def __init__(self):
        super().__init__('deal_cmd')
        
        # 订阅命令消息
        self.create_subscription(String, '/command', self.command_callback, 10)
        # 订阅中间命令消息
        self.create_subscription(CtrlCmd, '/mid_cmd', self.mid_cmd_callback, 10)
        
        # 初始化发布器
        self.pub = self.create_publisher(CtrlCmd, '/ctrl_cmd', 1)
        
        # 车辆控制参数
        self.current_command = None  # 当前命令
        self.mid_cmd = None         # 中间命令
        self.vehicle_stopped = False
        self.vehicle_paused = False  # 新增：暂停发布，让权给特殊脚本
        self.stop_start_time = None
        self.stop_duration = 4.0     # 停车持续时间（秒）

        # 创建定时器替代 rate.sleep()
        self.create_timer(0.2, self._publish_cmd) # 10 Hz

    def command_callback(self, msg):
        """处理命令消息"""
        self.current_command = msg.data
        if msg.data == "STOP":
            self.get_logger().info("收到停车命令")
            self.vehicle_stopped = True
            self.stop_start_time = self.get_clock().now()
        elif msg.data == "RESUME":
            self.get_logger().info("收到恢复运动命令")
            self.vehicle_stopped = False
        elif msg.data == "PAUSE":
            self.get_logger().info("收到暂停命令，让权给特殊脚本")
            self.vehicle_paused = True
        elif msg.data == "CONTINUE":
            self.get_logger().info("收到继续命令，恢复控制权")
            self.vehicle_paused = False
        elif msg.data == "REMOVE":
            self.get_logger().info("收到移除命令，恢复中间命令")
            self.current_command = None

    def mid_cmd_callback(self, msg):
        """处理中间命令消息"""
        self.mid_cmd = msg

    def _publish_cmd(self):
        """根据当前状态发布消息"""
        # 如果处于暂停状态（让权给特殊脚本），则不发布任何消息
        if self.vehicle_paused:
            return

        current_time = self.get_clock().now()
        
        if self.vehicle_stopped:
            # 发布停车消息
            cmd = CtrlCmd()
            cmd.ctrl_cmd_gear = 4      # 停车档
            cmd.ctrl_cmd_velocity = 0.0
            cmd.ctrl_cmd_steering = 0.0
            cmd.ctrl_cmd_brake = 1     # 刹车
                
            self.pub.publish(cmd)
            
            # 检查停车时间
            elapsed_time = (current_time - self.stop_start_time).nanoseconds / 1e9
            if elapsed_time >= self.stop_duration:
                self.get_logger().info("30秒停车结束，恢复运动")
                self.vehicle_stopped = False
        else:
            # 如果没有停车，发布中间命令
            if self.mid_cmd:
                self.pub.publish(self.mid_cmd)

def main(args=None):
    rclpy.init(args=args)
    node = DealCmdNode()
    try:
        rclpy.spin(node)
    except KeyboardInterrupt:
        pass
    finally:
        node.destroy_node()
        rclpy.shutdown()

if __name__ == "__main__":
    main()
