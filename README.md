# FreeRTOS-Car-Security-Terminal

基于 STM32 + FreeRTOS 车载防盗定位终端整机项目
车载定位、GPS 解析、WiFi-TCP 云端上报、远程舵机锁控、异常告警、OLED 本地显示、硬件看门狗故障自愈、STOP 低功耗休眠一体化嵌入式工程

## 项目简介

本项目面向车载安防场景，实现车辆定位防盗整套业务逻辑，依托 FreeRTOS 抢占式多任务内核完成任务调度、任务间通信与资源隔离；搭载 ESP 系列 WiFi 模组完成 TCP 网络通信，GPS 模块获取经纬度定位，ADC 采集电池电压、光照传感器、拆盖人体感应检测异常告警；OLED 屏幕实时展示设备状态、定位、电量；支持硬件看门狗卡死自愈、空闲钩子低功耗休眠，长时间车载稳定运行。

### 核心业务功能

1. **GPS 定位解析**：解析 NMEA-0183 协议，提取经纬度坐标缓存上报云端
2. **多传感器采集**：电池电压 ADC 采样、光敏检测、拆盖触发感应检测
3. **WiFi TCP 云端通信**：AT 指令配置 WiFi、TCP 长连接，周期上传定位 + 传感器数据
4. **异常告警上报**：低电量、拆盖异动等事件封装日志推送服务器
5. **OLED 本地可视化**：电量、光照、经纬度、设备联网状态实时显示
6. **平台远程控制**：云端下发指令驱动舵机完成车辆锁具开关控制
7. **硬件看门狗整机监控**：多任务心跳检测，业务卡死自动系统复位
8. **低功耗休眠**：FreeRTOS 空闲钩子进入 STM32 STOP 模式，外部中断唤醒整机

## 技术栈

- 编程语言：标准 C 语言
- 主控芯片：STM32 系列
- 实时操作系统：FreeRTOS V9+
- 外设驱动：OLED (I2C)、GPS (NMEA 串口)、WiFi 模组 (AT 指令串口)、ADC、人体感应、舵机、独立硬件看门狗 (IWDG)
- 通信方式：串口 AT、TCP 客户端、消息队列、互斥锁、二值信号量、事件组

## FreeRTOS 多任务架构设计

### 任务优先级排布（由高到低）

```
#define Task_WatchdogFeed_PRORITY    (tskIDLE_PRIORITY+6)  // 最高：看门狗心跳检测、硬件喂狗
#define Task_Upload_PRORITY          (tskIDLE_PRIORITY+5)  // WiFi联网、TCP数据上传
#define Task_SensorSample_PRORITY    (tskIDLE_PRIORITY+4)  // GPS解析+ADC传感器周期采集
#define Task_ServerCmd_PRORITY       (tskIDLE_PRIORITY+3)  // 云端指令解析、舵机开关锁控制
#define Task_OLEDShow_PRORITY        (tskIDLE_PRIORITY+2)  // OLED屏幕刷新（最低优先级）
```

任务栈统一配置：`#define TASK_STACK_512  512`
