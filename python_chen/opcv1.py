import cv2
import numpy as np

# 打开摄像头：0=内置，1=外接，试错即可
cap = cv2.VideoCapture(0)
# 设置画面分辨率
cap.set(cv2.CAP_PROP_FRAME_WIDTH, 640)
cap.set(cv2.CAP_PROP_FRAME_HEIGHT, 480)

# 标靶边长
target_size = 5

while True:
    # 读取摄像头画面
    ret, frame = cap.read()
    if not ret:
        print("摄像头打开失败")
        break

    # 图像处理流程（彩色转灰度→高斯模糊去噪→二值化→轮廓检测）
    gray = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)  # 彩色转灰度
    blur = cv2.GaussianBlur(gray, (5, 5), 0)  # 高斯模糊，去噪点
    # 二值化：黑标靶变白，白背景变黑（阈值127可微调，0-255之间）
    ret, thresh = cv2.threshold(blur, 127, 255, cv2.THRESH_BINARY_INV)
    # 轮廓检测：找画面中的所有轮廓
    contours, hierarchy = cv2.findContours(thresh, cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_SIMPLE)

    # 筛选轮廓：只保留正方形、面积匹配5cm标靶的轮廓（零基础先跑通，后续再微调）
    for cnt in contours:
        # 计算轮廓近似多边形
        approx = cv2.approxPolyDP(cnt, 0.02 * cv2.arcLength(cnt, True), True)
        # 筛选条件1：4条边（正方形）
        if len(approx) == 4:
            # 计算轮廓面积和外接矩形
            area = cv2.contourArea(cnt)
            x, y, w, h = cv2.boundingRect(approx)
            # 筛选条件2：宽高比接近1（正方形，0.9-1.1之间，避免长方形）
            aspect_ratio = float(w) / h
            if 0.9 < aspect_ratio < 1.1 and area > 100:  # area>100过滤小噪点
                # 框选标靶（画绿色矩形）
                cv2.rectangle(frame, (x, y), (x + w, y + h), (0, 255, 0), 2)
                # 计算标靶中心坐标(cx, cy)
                cx = x + w // 2
                cy = y + h // 2
                # 画中心红点
                cv2.circle(frame, (cx, cy), 3, (0, 0, 255), -1)
                # 显示中心坐标
                cv2.putText(frame, f"Center: ({cx},{cy})", (cx - 50, cy - 10),
                            cv2.FONT_HERSHEY_SIMPLEX, 0.5, (255, 0, 0), 1)
                print(f"实际距离D(cm)：40 ，像素宽度Wp：{w}")  # w就是标靶的像素宽度

    # 显示处理后的画面
    cv2.imshow("Target Detect", frame)
    # 按q键退出程序（零基础记住：想停就按q）
    if cv2.waitKey(1) & 0xFF == ord('q'):
        break

# 释放摄像头，关闭所有窗口（必写，否则摄像头会被占用）
cap.release()
cv2.destroyAllWindows()