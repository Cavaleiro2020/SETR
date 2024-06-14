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
                        param1=60, param2=20, minRadius=40, maxRadius=60)

        if circles is not None:
            circles = np.uint16(np.around(circles))  # Convert circle parameters to integers
            # Access the first circle in the first array element (circles[0][0])
            a, b, _ = circles[0][0]
            return [a, b]
        
        return [-1,-1]
        
    # Function to detect ball in a frame
    def detect_ball(self):
        # Capture frame
        frame = self.picam2.capture_array()
        
        # white ball
        #lower_color = np.array([0, 0, 190])
        #upper_color = np.array([255, 255, 255])
        
        # small ball and red ball
        #lower_color = np.array([0, 0, 180])
        #upper_color = np.array([255, 255, 255])
        
        # ------------ Declare lower and upper hsv color ------------
        lower_color = np.array([0, 0, 190])
        upper_color = np.array([255, 255, 255])
        
        # Convert the frame to HSV color space
        blurred = cv2.GaussianBlur(frame, (11, 11), 0)
        hsv_frame = cv2.cvtColor(blurred, cv2.COLOR_BGR2HSV)
    
        # Create a binary mask for the color of the ball
        mask = cv2.inRange(hsv_frame, lower_color, upper_color)
    
        # Apply morphological operations to remove noise
        mask = cv2.erode(mask, None, iterations=1)
        mask = cv2.dilate(mask, None, iterations=1)
    
        # Find contours in the mask
        cnts, _ = cv2.findContours(mask.copy(), cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_SIMPLE)
    
        if len(cnts) > 0:
            c = max(cnts, key=cv2.contourArea)
            ((x, y), radius) = cv2.minEnclosingCircle(c)
        
            # Check if the detected circle meets a minimum size requirement
            if radius > 10:
                return [int(x), int(y)]
    
        return [-1,-1]

    def __del__(self):
        # cleanup resources
        self.picam2.stop()
