from picamera2 import Picamera2
import cv2
import numpy as np

class Camera:
    def __init__(self):
        self.picam2 = Picamera2()
        config = self.picam2.create_still_configuration(main={"size": (600, 600)})
        config['controls']['FrameRate'] = 60
        self.picam2.configure(config)
        self.picam2.start()
        self.frame = None
    
    def vision(self):
        # Capture frame
        self.frame = self.picam2.capture_array()
            
        # Convert to grayscale
        gray = cv2.cvtColor(self.frame, cv2.COLOR_BGR2GRAY)

        # Apply blur with a 3x3 kernel
        gray_blurred = cv2.blur(gray, (3, 3))

        # Detect circles using Hough Transform
        circles = cv2.HoughCircles(gray_blurred, cv2.HOUGH_GRADIENT, 1.3, 500,
                        param1=60, param2=20, minRadius=25, maxRadius=30)

        if circles is not None:
            circles = np.uint16(np.around(circles))  # Convert circle parameters to integers
            # Access the first circle in the first array element (circles[0][0])
            a, b, _ = circles[0][0]
            return [a, b]
        
        return [-1,-1]
        
        

    def __del__(self):
        # cleanup resources
        self.picam2.stop()
