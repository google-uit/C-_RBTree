from setuptools import find_packages, setup
from glob import glob

package_name = 'yolo_ros'

setup(
    name=package_name,
    version='0.0.0',
    packages=find_packages(exclude=['test']),
    package_data={
        'yolo_ros': ['*.txt'],
    },
    data_files=[
        ('share/ament_index/resource_index/packages',
            ['resource/' + package_name]),
        ('share/' + package_name, ['package.xml']),
        ('share/' + package_name + '/launch', glob('launch/*.launch.py')),
        (f'share/yolo_ros', glob('share/*')),
    ],
    install_requires=['setuptools', 'rclpy', 'vision_msgs','pyzbar'],  # 添加 vision_msgs 依赖
    zip_safe=True,
    maintainer='orangepi',
    maintainer_email='orangepi@todo.todo',
    description='YOLO ROS2 package for object detection',
    license='Apache License 2.0',
    extras_require={
        'test': [
            'pytest',
        ],
    },
    entry_points={
        'console_scripts': [
            'yolov5_qr_node.py = yolo_ros.yolov5_node:main',
            'deal_cmd_node = yolo_ros.deal_cmd_node:main',
        ],
    },
)
