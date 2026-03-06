import numpy as np
import matplotlib.pyplot as plt
from scipy.optimize import curve_fit

# 步骤1：替换成自己采集的5组数据（必须一一对应！）
D_list = [40, 45, 50, 55, 60]  # 实际距离，cm
Wp_list = [73, 63, 53, 48, 43]  # 对应像素宽度，px


# 定义二次拟合函数：D = a*Wp² + b*Wp + c（线性误差大时用）
def quadratic_fun(Wp, a, b, c):
    return a * Wp**2 + b * Wp + c


# 二次拟合
popt_quad, pcov_quad = curve_fit(quadratic_fun, Wp_list, D_list)
a2, b2, c2 = popt_quad
quad_D = [quadratic_fun(w, a2, b2, c2) for w in Wp_list]
quad_error = np.mean(np.abs(np.array(quad_D) - np.array(D_list)))
print(f"二次测距公式：D = {a2:.6f} * Wp² + {b2:.4f} * Wp + {c2:.4f}")
print(f"二次拟合平均误差：{quad_error:.2f} cm")

