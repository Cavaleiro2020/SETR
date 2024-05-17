import cv2
from time import sleep
from picamera2 import Picamera2
import numpy as np

class Camera:
    def __init__(self):
        self.picam2 = Picamera2()
        self.picam2.start()
    
    def vision(self):
        while True:
            # Capture frame
            frame = self.picam2.capture_array()
            
            # Convert to grayscale
            gray = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)

            # Apply blur with a 3x3 kernel
            gray_blurred = cv2.blur(gray, (3, 3))

            # Detect circles using Hough Transform
            circles = cv2.HoughCircles(gray_blurred, cv2.HOUGH_GRADIENT, 1, 20,
                        param1=50, param2=30, minRadius=20, maxRadius=35)

            # Draw the first circle if found
            if circles is not None:
                circles = np.uint16(np.around(circles))  # Convert circle parameters to integers
                # Access the first circle in the first array element (circles[0][0])
                a, b, r = circles[0][0]
                cv2.circle(frame, (a, b), r, (0, 255, 0), 2)  # Draw green circle outline
                cv2.circle(frame, (a, b), 1, (0, 0, 255), 3)  # Draw small red circle at center
            else:
                print("No circle detected")
            
            # Show frame
            cv2.imshow('Frame', frame)
            
            # Wait for user command
            if cv2.waitKey(1) & 0xFF == ord('q'):
                break

    def __del__(self):
        # cleanup resources
        self.picam2.stop()
        cv2.destroyAllWindows()
