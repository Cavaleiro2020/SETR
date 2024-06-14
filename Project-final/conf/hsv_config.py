import cv2 as cv
import numpy as np
from time import sleep
from picamera2 import Picamera2

Winname = "Frame:"

def nothing(x):
    pass

cv.namedWindow('Frame:')
# H, S,V are for Lower Boundaries
#H2,S2,V2 are for Upper Boundaries
cv.createTrackbar('H',Winname,0,255,nothing)
cv.createTrackbar('S',Winname,0,255,nothing)
cv.createTrackbar('V',Winname,0,255,nothing)
cv.createTrackbar('H2',Winname,0,255,nothing)
cv.createTrackbar('S2',Winname,0,255,nothing)
cv.createTrackbar('V2',Winname,0,255,nothing)


picam2 = Picamera2()
config = picam2.create_still_configuration(main={"size": (600, 600)})
config['controls']['FrameRate'] = 60
picam2.configure(config)
picam2.start()
sleep(5)

while True:
	frame = picam2.capture_array()
	H = cv.getTrackbarPos('H', 'Frame:')
	S = cv.getTrackbarPos('S', 'Frame:')
	V = cv.getTrackbarPos('V', 'Frame:')
	H2 = cv.getTrackbarPos('H2', 'Frame:')
	S2 = cv.getTrackbarPos('S2', 'Frame:')
	V2 = cv.getTrackbarPos('V2', 'Frame:')
	blurred = cv.medianBlur(frame, 9)
	hsv = cv.cvtColor(blurred, cv.COLOR_BGR2HSV)
	lower_boundary = np.array([H, S, V])
	upper_boundary = np.array([H2,S2,V2])
	mask = cv.inRange(hsv, lower_boundary, upper_boundary)
	mask = cv.erode(mask, None, iterations=2)
	mask = cv.dilate(mask, None, iterations=2)
	final = cv.bitwise_and(frame, frame, mask=mask)
	cv.imshow("Frame:", final)

	if cv.waitKey(1) == ord('q'): break

cv.destroyAllWindows()
