from launch import LaunchDescription
from launch_ros.actions import Node
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from ament_index_python.packages import get_package_share_directory
import os


def generate_launch_description():
    pkg_share = get_package_share_directory('yolo_ros')

    return LaunchDescription([
        DeclareLaunchArgument('camera_id', default_value='1'),

        DeclareLaunchArgument(
            'model_path',
            default_value='best.rknn'),  # ← 不再带 share

        DeclareLaunchArgument('special_qr_content', default_value="'123'"),  # 字符串
        DeclareLaunchArgument(
            'turn_script_path',
            default_value=''),
        DeclareLaunchArgument('qr_interval',        default_value='1.0'),
        DeclareLaunchArgument('qr_physical_width',  default_value='0.1'),
        DeclareLaunchArgument('qr_stop_distance',   default_value='0.8'),

        DeclareLaunchArgument('conf_threshold', default_value='0.01'),
        DeclareLaunchArgument('visualization',  default_value='true'),

        DeclareLaunchArgument(
            'qr_code_folder',
            default_value=os.path.join(pkg_share, 'qr_codes')),

        Node(
            package='yolo_ros',
            executable='yolov5_qr_node.py',
            name='yolov5_qr_node',
            output='screen',
            parameters=[{
                'camera_id':          LaunchConfiguration('camera_id'),
                'model_path':         LaunchConfiguration('model_path'),
                'special_qr_content': LaunchConfiguration('special_qr_content'),
                'turn_script_path':   LaunchConfiguration('turn_script_path'),
                'qr_interval':        LaunchConfiguration('qr_interval'),
                'qr_physical_width':  LaunchConfiguration('qr_physical_width'),
                'qr_stop_distance':   LaunchConfiguration('qr_stop_distance'),
                'conf_threshold':     LaunchConfiguration('conf_threshold'),
                'visualization':      LaunchConfiguration('visualization'),
                'qr_code_folder':     LaunchConfiguration('qr_code_folder'),
            }]
        ),
        Node(
            package='yolo_ros',
            executable='deal_cmd_node',
            name='deal_cmd_node',
            output='screen'
        )
    ])
