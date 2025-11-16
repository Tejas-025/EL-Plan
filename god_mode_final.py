# rc_car_controller_final.py
import pygame
import serial
import time
import sys

SERIAL_PORT = 'COM4'
BAUD_RATE = 115200

class SteeringWheelController:
    def __init__(self):
        pygame.init()
        pygame.joystick.init()
        
        try:
            self.ser = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=1)
            time.sleep(2)
            print(f"✓ Connected to {SERIAL_PORT}")
        except serial.SerialException as e:
            print(f"✗ Error: {e}")
            sys.exit(1)
        
        if pygame.joystick.get_count() == 0:
            print("✗ No steering wheel detected!")
            sys.exit(1)
        
        self.joystick = pygame.joystick.Joystick(0)
        self.joystick.init()
        print(f"✓ Wheel: {self.joystick.get_name()}")
        print(f"  Axes: {self.joystick.get_numaxes()}, Buttons: {self.joystick.get_numbuttons()}\n")
        
        self.configure_controls()
        
    def configure_controls(self):
        print("="*60)
        print("CALIBRATION")
        print("="*60)
        
        print("\n1. CENTER steering wheel → ENTER")
        input()
        pygame.event.pump()
        center = [self.joystick.get_axis(i) for i in range(self.joystick.get_numaxes())]
        
        print("2. FULL LEFT → ENTER")
        input()
        pygame.event.pump()
        left = [self.joystick.get_axis(i) for i in range(self.joystick.get_numaxes())]
        
        print("3. FULL RIGHT → ENTER")
        input()
        pygame.event.pump()
        right = [self.joystick.get_axis(i) for i in range(self.joystick.get_numaxes())]
        
        # Find steering axis
        max_change = 0
        self.steering_axis = 0
        for i in range(self.joystick.get_numaxes()):
            change = abs(left[i] - right[i])
            if change > max_change:
                max_change = change
                self.steering_axis = i
        
        print(f"✓ Steering = Axis {self.steering_axis}")
        
        print("\n4. HOLD THROTTLE → ENTER")
        input()
        pygame.event.pump()
        time.sleep(0.1)
        
        # Detect throttle
        throttle_btn = None
        for i in range(self.joystick.get_numbuttons()):
            if self.joystick.get_button(i):
                throttle_btn = i
                break
        
        if throttle_btn is not None:
            self.throttle_button = throttle_btn
            self.use_buttons = True
            print(f"✓ Throttle = Button {throttle_btn}")
            
            print("\n5. HOLD BRAKE → ENTER")
            input()
            pygame.event.pump()
            time.sleep(0.1)
            
            for i in range(self.joystick.get_numbuttons()):
                if self.joystick.get_button(i):
                    self.brake_button = i
                    break
            
            print(f"✓ Brake = Button {self.brake_button}")
        else:
            # Axis-based pedals
            self.use_buttons = False
            throttle = [self.joystick.get_axis(i) for i in range(self.joystick.get_numaxes())]
            
            max_change = 0
            self.pedals_axis = 1
            for i in range(self.joystick.get_numaxes()):
                if i != self.steering_axis:
                    change = abs(throttle[i] - center[i])
                    if change > max_change:
                        max_change = change
                        self.pedals_axis = i
            
            print(f"✓ Pedals = Axis {self.pedals_axis}")
        
        print("\n" + "="*60)
        print("Ready!")
        print("="*60 + "\n")
    
    def map_value(self, value, in_min, in_max, out_min, out_max):
        return int((value - in_min) * (out_max - out_min) / (in_max - in_min) + out_min)
    
    def run(self):
        print("=== RC CAR ACTIVE ===")
        print("Ctrl+C to stop\n")
        
        clock = pygame.time.Clock()
        
        try:
            while True:
                pygame.event.pump()
                
                # ===== READ STEERING (separate variable) =====
                wheel_position_raw = self.joystick.get_axis(self.steering_axis)
                steering_angle = self.map_value(wheel_position_raw, -1.0, 1.0, 0, 180)
                steering_angle = max(0, min(180, int(steering_angle)))
                
                # ===== READ PEDALS (separate variable) =====
                if self.use_buttons:
                    throttle_state = self.joystick.get_button(self.throttle_button)
                    brake_state = self.joystick.get_button(self.brake_button)
                    
                    if throttle_state:
                        motor_speed = 255
                    elif brake_state:
                        motor_speed = -255
                    else:
                        motor_speed = 0
                    
                    status = f"T:{'ON' if throttle_state else 'OFF'} B:{'ON' if brake_state else 'OFF'}"
                else:
                    pedal_position_raw = self.joystick.get_axis(self.pedals_axis)
                    motor_speed = self.map_value(pedal_position_raw, -1.0, 1.0, 255, -255)
                    motor_speed = 0 if abs(motor_speed) < 20 else int(motor_speed)
                    status = f"Pedal:{pedal_position_raw:5.2f}"
                
                # ===== BUILD PACKET =====
                # Format: [START][STEERING][SPEED_HIGH][SPEED_LOW][CHECKSUM][END]
                START_BYTE = 0xAA
                END_BYTE = 0x55
                
                byte1_steering = steering_angle  # Byte 1 = steering (0-180)
                
                speed_converted = int(motor_speed) + 255  # Convert -255~255 to 0~510
                byte2_speed_high = (speed_converted >> 8) & 0xFF
                byte3_speed_low = speed_converted & 0xFF
                
                byte4_checksum = (byte1_steering + byte2_speed_high + byte3_speed_low) & 0xFF
                
                packet = bytes([START_BYTE, byte1_steering, byte2_speed_high, byte3_speed_low, byte4_checksum, END_BYTE])
                
                # ===== SEND =====
                self.ser.write(packet)
                
                # ===== DISPLAY =====
                print(f"\r🎮 STEER:{steering_angle:3d}° | {status} | SPEED:{int(motor_speed):4d} | " +
                      f"Packet[{byte1_steering:3d},{byte2_speed_high:3d},{byte3_speed_low:3d}]   ",
                      end='', flush=True)
                
                clock.tick(50)
                
        except KeyboardInterrupt:
            print("\n\n⚠ Stopping...")
        finally:
            # Send stop: steering=90, speed=0
            stop_packet = bytes([0xAA, 90, 0, 255, (90+0+255)&0xFF, 0x55])
            self.ser.write(stop_packet)
            time.sleep(0.1)
            self.ser.close()
            pygame.quit()
            print("✓ Stopped")

if __name__ == "__main__":
    controller = SteeringWheelController()
    controller.run()