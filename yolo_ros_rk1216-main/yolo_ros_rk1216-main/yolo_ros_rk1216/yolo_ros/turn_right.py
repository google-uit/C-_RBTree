#!/usr/bin/env python3
# -*- coding: utf-8 -*-
import rclpy
from rclpy.node import Node
from yhs_can_interfaces.msg import CtrlCmd
from std_msgs.msg import String
import os
import time

class TurnRightNode(Node):
    def __init__(self):
        super().__init__('turn_right_node')
        self.pub = self.create_publisher(CtrlCmd, '/ctrl_cmd', 10)
        self.cmd_pub = self.create_publisher(String, '/command', 10)
        # 读取同目录下的 turn_right.txt
        self.file_path = os.path.join(os.path.dirname(__file__), 'turn_right.txt')

    def read_commands_from_file(self):
        commands = []
        if not os.path.exists(self.file_path):
            self.get_logger().error(f"File not found: {self.file_path}")
            return commands
            
        try:
            with open(self.file_path, 'r') as f:
                for line in f:
                    parts = line.strip().split()
                    if len(parts) != 4:
                        self.get_logger().warn(f"Invalid command format: {line}")
                        continue
                    # 解析参数：档位、速度、转向角、消息条数
                    gear = int(float(parts[0]))
                    velocity = float(parts[1])
                    steering = float(parts[2])
                    message_count = int(float(parts[3]))
                    commands.append((gear, velocity, steering, message_count))
        except Exception as e:
            self.get_logger().error(f"Failed to read file: {e}")
        return commands

    def execute_commands(self, commands):
        # 10Hz发布频率
        period = 0.1
        
        for idx, (gear, velocity, steering, target_count) in enumerate(commands):
            expected_duration = target_count * period
            self.get_logger().info(f"Executing command {idx+1}: Gear={gear}, Velocity={velocity:.2f}, Steering={steering:.1f}, Messages={target_count} (Expected duration={expected_duration:.1f}s)")
            
            msg = CtrlCmd()
            msg.ctrl_cmd_gear = gear
            msg.ctrl_cmd_velocity = velocity
            msg.ctrl_cmd_steering = steering
            msg.ctrl_cmd_brake = 0 if abs(velocity) > 0.01 else 1
            
            start_time = self.get_clock().now().nanoseconds / 1e9
            
            for count in range(1, target_count + 1):
                if not rclpy.ok():
                    self.stop_vehicle()
                    return
                
                self.pub.publish(msg)
                
                if count % 10 == 0:
                    elapsed = (self.get_clock().now().nanoseconds / 1e9) - start_time
                    self.get_logger().info(f"Command {idx+1}: Published {count}/{target_count} msgs (elapsed {elapsed:.2f}s)")
                
                time.sleep(period)
            
            actual_duration = (self.get_clock().now().nanoseconds / 1e9) - start_time
            self.get_logger().info(f"Command {idx+1} completed. Published {target_count} messages in {actual_duration:.2f}s")
        
        self.stop_vehicle()

    def stop_vehicle(self):
        msg = CtrlCmd()
        msg.ctrl_cmd_gear = 4
        msg.ctrl_cmd_velocity = 0.0
        msg.ctrl_cmd_steering = 0.0
        msg.ctrl_cmd_brake = 1
        self.pub.publish(msg)

def main(args=None):
    rclpy.init(args=args)
    node = TurnRightNode()
    
    time.sleep(1)  # 等待 ROS 话题初始化
    
    # 发送暂停命令
    node.cmd_pub.publish(String(data='PAUSE'))
    
    commands = node.read_commands_from_file()
    if commands:
        node.execute_commands(commands)
    else:
        node.get_logger().warn("No valid commands found.")
    
    # 发送继续命令
    node.cmd_pub.publish(String(data='CONTINUE'))
    
    node.destroy_node()
    rclpy.shutdown()

if __name__ == '__main__':
    main()
