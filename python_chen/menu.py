import cv2
import numpy as np
import serial
import time
import keyboard
import threading

# 配置参数
SERIAL_PORT = 'COM9'
BAUDRATE = 115200
CAMERA_INDEX = 0  # 0/1/2
THRESHOLD_VAL = 127
SHOW_CAMERA = True

# 二次测距公式
a2 = 0.012473
b2 = -2.0978
c2 = 126.9113
FRAME_CX = 640 // 2

last_print_time = 0  # 上次打印的时间戳
PRINT_INTERVAL = 0.5  # 打印间隔（秒），可改为1.0实现每秒一次


# ====================== 全局状态 ======================
ser = None
cap = None

running = True          # 程序运行标志
task_running = False    # 任务执行标志

current_menu_item = 0   # 当前选中菜单项索引
MENU_ITEMS = [
    {"name": "功能1：单目测距", "func": None},
    {"name": "功能2：标靶对正", "func": None},
    {"name": "功能3：调出测距结果", "func": None},
    {"name": "功能4：擦除整个Flash", "func": None}
]

# 串口/摄像头初始化
def init_serial():
    global ser
    try:
        ser = serial.Serial(SERIAL_PORT, BAUDRATE, timeout=0.1)
        print(f"✅ 串口已连接：{SERIAL_PORT}")
        return True
    except Exception as e:
        print(f"❌ 串口连接失败：{e}")  # 修复多引号问题，统一格式
        return False

def init_camera():
    global cap
    if not SHOW_CAMERA:
        print("ℹ️已关闭摄像头画面显示")  # 统一符号，去掉多余空格
        return True
    for idx in [CAMERA_INDEX, 1, 2]:
        cap = cv2.VideoCapture(idx)
        if cap.isOpened():
            cap.set(cv2.CAP_PROP_FRAME_WIDTH, 640)
            cap.set(cv2.CAP_PROP_FRAME_HEIGHT, 480)
            print(f"✅摄像头已打开（索引：{idx}）")
            return True
    print(f"❌ 所有摄像头索引（0/1/2）都打开失败！")  # 统一符号
    return False

# 菜单显示
def show_menu():
    print("\033[2J\033[H", end="")
    print("=============================")
    print("          Talos              ")
    print("=============================")
    for i, item in enumerate(MENU_ITEMS):
        if i == current_menu_item:
            print(f"-> ({i+1}) {item['name']}")
        else:
            print(f"   ({i+1}) {item['name']}")
    print("=============================")
    print("↑↓选择 | 回车确认 | Ctrl+C终止当前任务")

# 核心功能实现
def mono_distance_task():
    global task_running, last_print_time
    task_running = True
    print("\n🚀 启动单目测距...")  # 统一符号，去掉错误的√
    ser.write(b"START_DIST\n")
    if SHOW_CAMERA:
        cv2.namedWindow("Talos - 单目测距", cv2.WINDOW_NORMAL)
        cv2.resizeWindow("Talos - 单目测距", 640, 480)  # 新增：固定窗口尺寸
    while running and task_running:
        if not cap.isOpened():
            break
        ret, frame = cap.read()
        if not ret:
            frame = np.zeros((480, 640, 3), dtype=np.uint8)
            cv2.putText(frame, "摄像头读取失败", (100, 240), cv2.FONT_HERSHEY_SIMPLEX, 1, (0,0,255), 2)
        else:
            gray = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)
            blur = cv2.GaussianBlur(gray, (5,5), 0)
            ret, thresh = cv2.threshold(blur, THRESHOLD_VAL, 255, cv2.THRESH_BINARY_INV)
            contours, _ = cv2.findContours(thresh, cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_SIMPLE)
            for cnt in contours:
                approx = cv2.approxPolyDP(cnt, 0.02*cv2.arcLength(cnt,True), True)
                if len(approx) == 4:
                    x,y,w,h = cv2.boundingRect(approx)
                    if 0.9 < w/h < 1.1 and cv2.contourArea(cnt) > 100:
                        target_cx = x + w//2
                        D = a2*w**2 + b2*w + c2
                        D = round(D,1)
                        err = target_cx - FRAME_CX

                        current_time = time.time()
                        if current_time - last_print_time >= PRINT_INTERVAL:
                            # 回传数据给STM32
                            timestamp = int(time.time())
                            dist_data = f"DIST:{timestamp},{D}\n"
                            err_data = f"ERR:{err}\n"
                            ser.write(dist_data.encode('utf-8'))
                            ser.write(err_data.encode('utf-8'))
                            # 终端打印
                            print(f"📏 距离：{D}cm | 🎯 偏移量：{err}px (Ctrl+C终止)", end='\r')
                            # 更新上次打印时间
                            last_print_time = current_time

                        cv2.rectangle(frame, (x,y), (x+w,y+h), (0,255,0), 2)
        if SHOW_CAMERA:
            cv2.imshow("Talos - 单目测距", frame)
            cv2.waitKey(1)
    task_running = False
    if SHOW_CAMERA:
        cv2.destroyAllWindows()
    print("\n🛑 单目测距已终止，返回菜单")  # 修复笔误：弹幕→单目
    show_menu()

def target_align_task():
    global task_running, last_print_time  # 新增：复用last_print_time
    task_running = True
    print("\n🎯 启动标靶对正...")
    ser.write(b"START_ALIGN\n")
    if SHOW_CAMERA:
        cv2.namedWindow("Talo"
                        "s - 标靶对正", cv2.WINDOW_NORMAL)
        cv2.resizeWindow("Talos - 标靶对正", 640, 480)  # 新增：固定窗口尺寸
    while running and task_running:

        if not cap.isOpened():
            break
        ret, frame = cap.read()
        if not ret:
            frame = np.zeros((480, 640, 3), dtype=np.uint8)
            cv2.putText(frame, "摄像头读取失败", (100, 240), cv2.FONT_HERSHEY_SIMPLEX, 1, (0,0,255), 2)
        else:
            gray = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)
            blur = cv2.GaussianBlur(gray, (5,5), 0)
            ret, thresh = cv2.threshold(blur, THRESHOLD_VAL, 255, cv2.THRESH_BINARY_INV)
            contours, _ = cv2.findContours(thresh, cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_SIMPLE)
            for cnt in contours:
                approx = cv2.approxPolyDP(cnt, 0.02*cv2.arcLength(cnt,True), True)
                if len(approx) == 4:
                    x,y,w,h = cv2.boundingRect(approx)
                    if 0.9 < w/h < 1.1 and cv2.contourArea(cnt) > 100:
                        target_cx = x + w//2
                        err = target_cx - FRAME_CX

                        current_time = time.time()
                        if current_time - last_print_time >= PRINT_INTERVAL:  # 新增：间隔打印
                            ser.write(f"ERR:{err}\n".encode())
                            print(f"🎯 偏移量：{err}px (Ctrl+C终止)", end='\r')
                            last_print_time = current_time

                        cv2.rectangle(frame, (x,y), (x+w,y+h), (0,255,0), 2)
                        cv2.line(frame, (FRAME_CX,0), (FRAME_CX,480), (255,0,0), 1)
        if SHOW_CAMERA:
            cv2.imshow("Talos - 标靶对正", frame)
            cv2.waitKey(1)
    task_running = False
    if SHOW_CAMERA:
        cv2.destroyAllWindows()
    print("\n🛑 标靶对正已终止，返回菜单")
    show_menu()



def show_dist_results():
    global task_running
    task_running = True
    print("\n📖 读取测距历史数据...")
    print("-----------------------------")

    # 1. 清空串口缓存（彻底清理历史数据）
    while ser.in_waiting:
        ser.read(ser.in_waiting)
        time.sleep(0.01)

    # 2. 发送读取指令
    ser.write(b"FLASH_R_DIST\n")

    # 3. 核心修改：**不判断结束标志，一直读到串口没数据为止**
    #    给足 5 秒超时，保证STM32完整回传所有数据
    start_time = time.time()
    while time.time() - start_time < 5:
        if ser.in_waiting:
            data = ser.readline().decode('utf-8', errors='ignore').strip()
            if data:
                print(data)
        time.sleep(0.01)

    print("-----------------------------")
    input("按回车返回菜单...")
    task_running = False
    show_menu()


def erase_flash():
    global task_running
    task_running = True  # 标记任务运行，屏蔽菜单干扰
    print("\n🧹 开始擦除Flash所有数据...")
    # 直接发送整片擦除指令，无需确认
    ser.write(b"FLASH_EC\n")
    time.sleep(2)  # 等待STM32完成擦除（Flash擦除需要一定时间）
    print("✅ Clear done")
    task_running = False  # 任务结束，恢复菜单
    input("按回车返回菜单...")
    show_menu()

# 绑定功能到菜单项
MENU_ITEMS[0]["func"] = mono_distance_task
MENU_ITEMS[1]["func"] = target_align_task
MENU_ITEMS[2]["func"] = show_dist_results
MENU_ITEMS[3]["func"] = erase_flash

# 键盘监听（核心修复：增加任务运行中校验）
def handle_keyboard():
    global current_menu_item, task_running, running
    while running:
        if not task_running:
            if keyboard.is_pressed('up'):
                if current_menu_item > 0:
                    current_menu_item -= 1
                    show_menu()
                time.sleep(0.2)  # 防抖
            elif keyboard.is_pressed('down'):
                if current_menu_item < len(MENU_ITEMS) - 1:
                    current_menu_item += 1
                    show_menu()
                time.sleep(0.2)
            elif keyboard.is_pressed('enter'):
                # 新增：只有任务未运行时才启动，避免重复线程
                threading.Thread(target=MENU_ITEMS[current_menu_item]["func"]).start()
                time.sleep(0.2)
        else:
            if keyboard.is_pressed('ctrl+c'):
                task_running = False
                time.sleep(0.2)
        # 全局退出
        if keyboard.is_pressed('q'):
            running = False
            task_running = False
            print("\n🔚 退出程序...")
            break
        time.sleep(0.1)

# 主函数
if __name__ == "__main__":
    if not init_serial() or not init_camera():
        exit(1)
    show_menu()

    handle_keyboard()
    # 资源释放
    if ser:
        ser.close()
    if cap:
        cap.release()
    cv2.destroyAllWindows()
    print("✅ 资源已释放，程序结束")