#include "pid.h"

float pid_set = 0; 		//目标值
float pid_now = 0; 		//当前值（上位机传入的偏移量）
float pid_err = 0; 		//偏差值（set-now）
float pid_err_last = 0; // 上次偏差值
float pid_err_sum = 0;  //积分累计
float pid_output = 0;   //pid输出（传入舵机的目标角度）

float PID_Compute (float set, float now)
{
	//计算偏差
	pid_err = set-now;
	//积分累计(+限幅，防止饱和)
	pid_err_sum += pid_err;
	if(pid_err_sum > 100) pid_err_sum =  100;
	if(pid_err_sum <-100) pid_err_sum = -100;
	//pid公式
	pid_output = PID_KP * pid_err + PID_KI*pid_err_sum + PID_KD * (pid_err - pid_err_last);
	pid_err_last = pid_err;
	if(pid_output > 45) pid_output = 45;
	if(pid_output <-45) pid_output =-45;
	return pid_output;
}


