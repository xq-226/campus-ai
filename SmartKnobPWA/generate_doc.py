#!/usr/bin/env python3
"""
生成项目设计文档 Word 版本
输入: epro2 项目 + firmware 固件 + PWA APP
输出: D:\嵌赛\文档.docx
"""
import json, os, glob, sys
from datetime import datetime
from docx import Document
from docx.shared import Inches, Pt, Cm, RGBColor
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.enum.table import WD_TABLE_ALIGNMENT
from docx.enum.style import WD_STYLE_TYPE
from docx.oxml.ns import qn
from docx.oxml import OxmlElement

sys.stdout.reconfigure(encoding='utf-8')

# ============================================================
# 读取设计数据
# ============================================================

# 读取 epro2 project json
try:
    with open('D:/嵌赛/epro2_extracted/project2.json', 'r', encoding='utf-8') as f:
        project_info = json.load(f)
except:
    project_info = {"title": "FOC触感反馈智能旋钮", "description": "可编程触感反馈智慧旋钮"}

# 读取 design_data.json
try:
    with open('D:/嵌赛/design_data.json', 'r', encoding='utf-8') as f:
        design_data = json.load(f)
except:
    design_data = {}

# Firmware files
firmware_root = 'D:/嵌赛/firmware'
firmware_files = {}
for root, dirs, files in os.walk(firmware_root):
    for fn in files:
        if fn.endswith(('.h', '.cpp', '.c', '.py', '.ini', '.csv', '.json', '.md')):
            rel = os.path.relpath(os.path.join(root, fn), firmware_root)
            try:
                with open(os.path.join(root, fn), 'r', encoding='utf-8') as f:
                    firmware_files[rel] = f.read()
            except:
                pass

# PWA files
pwa_root = 'D:/嵌赛/SmartKnobPWA'
pwa_files = {}
for fn in ['index.html', 'manifest.json', 'sw.js']:
    try:
        with open(os.path.join(pwa_root, fn), 'r', encoding='utf-8') as f:
            pwa_files[fn] = f.read()
    except:
        pass

print(f"Firmware files: {len(firmware_files)}, PWA files: {len(pwa_files)}")

# ============================================================
# 创建文档
# ============================================================
doc = Document()

# 设置默认样式
style = doc.styles['Normal']
font = style.font
font.name = '微软雅黑'
font.size = Pt(11)
style.paragraph_format.space_after = Pt(6)
style.paragraph_format.line_spacing = 1.5

# 设置中文字体
rPr = style.element.get_or_add_rPr()
rFonts = OxmlElement('w:rFonts')
rFonts.set(qn('w:eastAsia'), '微软雅黑')
rPr.append(rFonts)

# Heading styles
for i in range(1, 4):
    h_style = doc.styles[f'Heading {i}']
    h_style.font.color.rgb = RGBColor(0x1A, 0x1A, 0x2E)
    h_rPr = h_style.element.get_or_add_rPr()
    h_rFonts = OxmlElement('w:rFonts')
    h_rFonts.set(qn('w:eastAsia'), '微软雅黑')
    h_rPr.append(h_rFonts)

def add_para(text, bold=False, size=None, color=None, align=None):
    p = doc.add_paragraph()
    run = p.add_run(text)
    run.font.name = '微软雅黑'
    rPr = run._element.get_or_add_rPr()
    rFonts = OxmlElement('w:rFonts')
    rFonts.set(qn('w:eastAsia'), '微软雅黑')
    rPr.append(rFonts)
    if bold: run.bold = True
    if size: run.font.size = Pt(size)
    if color: run.font.color.rgb = color
    if align: p.alignment = align
    return p

def add_table(headers, rows, col_widths=None):
    table = doc.add_table(rows=1 + len(rows), cols=len(headers))
    table.style = 'Light Grid Accent 1'
    table.alignment = WD_TABLE_ALIGNMENT.CENTER
    # Header
    for i, h in enumerate(headers):
        cell = table.rows[0].cells[i]
        cell.text = h
        for p in cell.paragraphs:
            for run in p.runs:
                run.bold = True
                run.font.size = Pt(10)
    # Rows
    for ri, row in enumerate(rows):
        for ci, val in enumerate(row):
            cell = table.rows[ri + 1].cells[ci]
            cell.text = str(val)
            for p in cell.paragraphs:
                for run in p.runs:
                    run.font.size = Pt(10)
    doc.add_paragraph()
    return table

def add_code_block(code, max_lines=60):
    lines = code.split('\n')[:max_lines]
    text = '\n'.join(lines)
    p = doc.add_paragraph()
    run = p.add_run(text)
    run.font.name = 'Consolas'
    run.font.size = Pt(8)
    run.font.color.rgb = RGBColor(0x33, 0x33, 0x33)
    # Gray background box
    pPr = p._element.get_or_add_pPr()
    shd = OxmlElement('w:shd')
    shd.set(qn('w:fill'), 'F5F5F5')
    shd.set(qn('w:val'), 'clear')
    pPr.append(shd)
    return p

# ============================================================
# 封面
# ============================================================
for _ in range(6):
    doc.add_paragraph()

add_para('FOC触感反馈智能旋钮', bold=True, size=28,
         color=RGBColor(0x1A, 0x1A, 0x2E), align=WD_ALIGN_PARAGRAPH.CENTER)
add_para('面向视障人士的可编程力反馈交互终端', bold=True, size=16,
         color=RGBColor(0xE9, 0x45, 0x60), align=WD_ALIGN_PARAGRAPH.CENTER)
doc.add_paragraph()
add_para('项目设计文档', bold=False, size=14,
         color=RGBColor(0x88, 0x88, 0x88), align=WD_ALIGN_PARAGRAPH.CENTER)
doc.add_paragraph()
add_para(f'文档版本：v1.0    日期：2026-07-09', size=11,
         color=RGBColor(0x88, 0x88, 0x88), align=WD_ALIGN_PARAGRAPH.CENTER)
add_para(f'硬件平台：ESP32-S3 / ESP32-P4    固件框架：Arduino + FreeRTOS', size=11,
         color=RGBColor(0x88, 0x88, 0x88), align=WD_ALIGN_PARAGRAPH.CENTER)

doc.add_page_break()

# ============================================================
# 目录占位
# ============================================================
doc.add_heading('目  录', level=1)
add_para('（请在 Word 中右键此处 → 更新域 → 插入目录）', size=10, color=RGBColor(0x88, 0x88, 0x88))
doc.add_page_break()

# ============================================================
# 第一章 项目概述
# ============================================================
doc.add_heading('第一章  项目概述', level=1)

doc.add_heading('1.1 项目背景', level=2)
add_para('全球约有 2.85 亿视障人士，其中完全失明者约 3900 万。视障人士在日常生活中面临三大核心痛点：'
         '（1）智能家居设备依赖手机屏幕操作，视觉依赖性强；'
         '（2）外出时无法自主阅读药品说明、菜单、路牌等文字信息；'
         '（3）遇险时难以快速发出求助信号。')

add_para('本项目基于 ESP32-P4/ESP32-S3 微控制器，打造面向视障人士的可编程力反馈交互终端——"智能旋钮"。'
         '通过软件定义物理阻尼与多模态反馈技术，构建全程无需视觉依赖的盲操作智能交互方案，'
         '将实体旋钮的直觉操作与现代智能家居、AI 视觉技术深度融合。')

doc.add_heading('1.2 项目目标', level=2)
add_para('本项目旨在实现四大核心功能：')

add_table(
    ['序号', '核心功能', '技术方案', '对应硬件'],
    [
        ['1', '可编程力反馈交互', 'FOC磁场定向控制 + SimpleFOC库 + 触觉效果叠加', 'TMC6300电机驱动 + AS5047P磁编码器 + 无刷电机'],
        ['2', '多设备联动控制', 'MQTT/BLE/WiFi三重通信 + 语音指令识别', 'ESP32-S3 WiFi/BLE + CX800语音芯片'],
        ['3', '多模态状态反馈', '触觉(力矩叠加) + 语音(UART合成) + 震动(PWM马达)', 'CX800 + HX711压力传感器 + 振动马达'],
        ['4', '摄像头智能感知', 'TFLite Micro + MobileNet SSD + 云端OCR API', 'OV2640摄像头(200万像素) + ESP32-P4 AI加速器'],
    ]
)

doc.add_heading('1.3 设计参考', level=2)
add_para('本项目硬件方案参考国外开源项目 SmartKnob (https://github.com/scottbez1/smartknob)，'
         '在原版基础上重新设计机械结构和 PCB，适配国内可采购的电机与元器件，'
         '同时扩展软件功能：音乐播放器、太空人动画、电脑音量控制、SurfaceDial 功能、'
         '以及面向视障人士的 OCR 文字识别、障碍物检测、紧急求助等功能。')

doc.add_page_break()

# ============================================================
# 第二章 硬件设计
# ============================================================
doc.add_heading('第二章  硬件设计', level=1)

doc.add_heading('2.1 整体架构', level=2)
add_para('系统由三块 PCB 组成：主控板（4层板）、下载/音频板（2层板）、屏幕转接板（2层板），'
         '采用 1S 锂电池供电，USB Type-C 充电与数据通信。PCB 材质 FR-4，板厚 1.0mm。')

add_table(
    ['子系统', '核心芯片', '通信接口', '功能说明'],
    [
        ['主控制器', 'ESP32-S3 / ESP32-P4', '-', '双核处理器，240MHz/360MHz，WiFi/BLE 5.0，支持 DVP 摄像头接口，内置 AI 加速器(P4)'],
        ['电机驱动', 'TMC6300-LA', '6 路 PWM', '三相无刷电机驱动，内置 3 个半桥，最大 2A，支持 1S 锂电池低压平台'],
        ['角度传感器', 'AS5047P', 'SPI (10MHz)', '14-bit 磁性旋转位置传感器，动态角度误差补偿(DAEC)，用于 FOC 位置环反馈'],
        ['压力检测', 'HX711 + 应变片×4', '2 线 (SCK/DOUT)', '24-bit ΔΣ ADC，差分输入，惠斯通电桥，检测旋钮按压压力'],
        ['语音合成', 'CX800', 'UART (115200)', '中文语音合成芯片，支持 GB2312/UTF-8 文本，用于操作反馈与信息朗读'],
        ['USB 接口', 'USB Type-C + CH340K', 'USB 2.0', 'Type-C 正反插双功能：正面→CH340K 下载/串口，反面→CX800 文件系统'],
        ['摄像头', 'OV2640', 'DVP 8-bit 并行', '200 万像素 (UXGA 1600×1200)，JPEG 输出，用于文字识别和障碍物检测'],
        ['显示屏', '圆形 LCD/OLED', 'SPI', '圆形显示屏，用于状态指示、菜单显示、摄像头预览'],
        ['电源管理', 'AMS1117-3.3 + 锂电池充电 IC', '-', '5V→3.3V LDO，锂电池充电管理，支持 USB 供电和电池供电切换'],
        ['用户交互', '按键 + RGB LED + 振动马达', 'GPIO / PWM', '中心按键(多功能) + 2个辅助按键 + WS2812 RGB LED + 振动马达'],
    ]
)

doc.add_heading('2.2 主控板 PCB 设计', level=2)
add_para('主控板为 4 层板，叠层结构：Top Layer(信号) → GND(地层) → VCC(电源层) → Bottom Layer(信号)。')

# PCB layer info
pcb_layers = design_data.get('layers', {})
if pcb_layers:
    rows = []
    for lid, layer in sorted(pcb_layers.items()):
        rows.append([lid, layer.get('layerName', ''), layer.get('layerType', ''), layer.get('activeColor', '#000')])
    if rows:
        add_table(['层 ID', '层名称', '类型', '颜色'], rows[:15])

doc.add_heading('2.3 ESP32 引脚分配表', level=2)
add_table(
    ['功能模块', '信号', 'GPIO', '方向', '说明'],
    [
        ['TMC6300 电机驱动', 'UH / UL', '4 / 5', 'OUT', 'A 相上下桥臂 PWM'],
        ['', 'VH / VL', '6 / 7', 'OUT', 'B 相上下桥臂 PWM'],
        ['', 'WH / WL', '15 / 16', 'OUT', 'C 相上下桥臂 PWM'],
        ['', 'EN', '14', 'OUT', '电机使能 (高有效)'],
        ['AS5047P 磁编码器', 'CS / SCK', '10 / 12', 'OUT', 'SPI 片选 / 时钟 (10MHz)'],
        ['', 'MISO / MOSI', '13 / 11', 'IN / OUT', 'SPI 数据读取 / 写入 (14-bit)'],
        ['HX711 压力传感器', 'SCK / DOUT', '8 / 9', 'OUT / IN', '时钟信号 / 24-bit ADC 数据输出'],
        ['CX800 语音芯片', 'TX / RX', '17 / 18', 'OUT / IN', 'UART1 发送(文本指令) / 接收(状态)'],
        ['', 'BUSY', '19', 'IN', '芯片忙信号 (可选)'],
        ['OV2640 摄像头', 'D0~D7', '20~27', 'IN', '8-bit 并行像素数据 (DVP)'],
        ['', 'PCLK / VSYNC', '28 / 29', 'IN', '像素时钟 / 帧同步'],
        ['', 'HREF / XCLK', '30 / 31', 'IN / OUT', '行同步 / 20MHz 主时钟输出'],
        ['', 'SDA / SCL', '32 / 33', 'I/O', 'SCCB 配置接口 (类 I2C)'],
        ['圆形显示屏', 'CS / DC', '34 / 35', 'OUT', 'SPI 片选 / 数据命令选择'],
        ['', 'SCK / MOSI', '36 / 37', 'OUT', 'SPI 时钟 / SPI 数据'],
        ['', 'RST / BL', '39 / 40', 'OUT', '显示屏复位 / 背光 PWM 控制'],
        ['用户交互', 'BTN_CENTER', '0', 'IN', '中心多功能按键 (内置上拉)'],
        ['', 'BTN_AUX1/2', '1 / 2', 'IN', '辅助按键 1/2 (摄像头/返回)'],
        ['', 'LED_RGB', '38', 'OUT', 'WS2812 RGB LED 状态指示'],
        ['', 'VIB_MOTOR', '42', 'OUT', '振动马达 PWM (5kHz)'],
        ['I2C 扩展', 'SDA / SCL', '47 / 48', 'I/O', 'I2C 通用扩展接口'],
    ]
)

doc.add_heading('2.4 USB Type-C 双功能设计', level=2)
add_para('本项目 USB Type-C 接口采用创新设计——通过 CC1/CC2 引脚检测插头方向，'
         '实现正反插不同功能：')
add_para('• 正面插入 → CC1 检测到下拉 → 切换至 CH340K 串口下载电路 → 用于固件烧录和调试')
add_para('• 反面插入 → CC2 检测到下拉 → 切换至 CX800 语音芯片 USB 文件系统 → 用于语音文件管理和更新')

doc.add_page_break()

# ============================================================
# 第三章 固件设计
# ============================================================
doc.add_heading('第三章  固件设计', level=1)

doc.add_heading('3.1 开发环境与框架', level=2)
add_table(
    ['项目', '选型'],
    [
        ['开发 IDE', 'VS Code + PlatformIO'],
        ['编译框架', 'Arduino (ESP32 Arduino Core)'],
        ['RTOS', 'FreeRTOS (ESP-IDF 内置)'],
        ['目标平台', 'ESP32-S3 (主) / ESP32-P4 (AI 升级)'],
        ['FOC 库', 'SimpleFOC v2.3.2 (SVPWM + 电流环 + 速度环 + 位置环)'],
        ['UI 框架', 'LVGL v8.3 (高对比度无障碍主题)'],
        ['显示驱动', 'TFT_eSPI v2.5.0'],
        ['摄像头驱动', 'ESP32-Camera (esp32-camera)'],
        ['JSON 解析', 'ArduinoJson v6.21'],
        ['通信', 'PubSubClient (MQTT) + BLEDevice (BLE) + WiFi (STA模式)'],
    ]
)

doc.add_heading('3.2 固件项目结构', level=2)
add_table(
    ['目录/文件', '功能说明', '关键类/函数'],
    [
        ['include/config.h', '全局配置文件：全部 GPIO 引脚映射 + 电机/PID/触觉/通信/任务参数宏定义', 'PIN_* 系列宏, MOTOR_*, FOC_*, HAPTIC_*, TASK_*'],
        ['src/main.cpp', '主程序入口：setup() 初始化 8 个子系统 + 创建 7 个 FreeRTOS 任务 + loop() 事件处理', 'setup(), taskFOControl(), taskSensorRead(), taskDisplayUI()…'],
        ['src/motor/foc_controller.h/.cpp', 'FOC 电机控制器：SimpleFOC 封装，SVPWM 调制，三级级联 PID，6 种控制模式', 'FOCController 类: begin(), loop(), computeDetentTorque(), setMode()'],
        ['src/motor/haptic_effects.h/.cpp', '可编程触觉效果库：8 种场景预设 + 7 种震动模式 + 压力自适应', 'HapticEffects 类: loadPreset(), playVibration(), computePatternIntensity()'],
        ['src/sensors/as5047p.h/.cpp', 'AS5047P 14-bit 磁编码器驱动：SPI 通信(10MHz/Mode1)，多圈计数，速度低通滤波', 'AS5047P 类: update(), getTotalAngle(), zeroCalibration()'],
        ['src/sensors/hx711.h/.cpp', 'HX711 24-bit ADC 压力传感器：惠斯通电桥读取，手势状态机（短按/长按/双击）', 'HX711 类: update(), getGesture(), getPressureNormalized()'],
        ['src/audio/cx800_voice.h/.cpp', 'CX800 语音合成芯片：UART 文本帧发送，4 级优先级消息队列，67 条预置语音', 'CX800Voice 类: speak(), announceTemperature(), update()'],
        ['src/smart_home/device_control.h/.cpp', '智能家居设备管理：9 种设备类型 + 4 种场景模式 + MQTT/HTTP/BLE 三通道', 'DeviceController 类: light*(), ac*(), tv*(), music*(), scene*()'],
        ['src/camera/ov2640.h/.cpp', 'OV2640 摄像头 DVP 驱动：1600×1200 JPEG，自动白平衡/曝光/增益', 'OV2640Camera 类: begin(), captureFrame(), setFrameSize()'],
        ['src/camera/ocr_engine.h/.cpp', 'OCR 文字识别引擎：本地 TFLite + 云端 API 双模式，4 种识别模式', 'OCREngine 类: recognizeMedicine(), recognizeMenu(), localInference()'],
        ['src/camera/obstacle_detect.h/.cpp', '障碍物检测器：帧差法(快) + MobileNet SSD(准)，5 方向分类，单目距离估计', 'ObstacleDetector 类: detect(), classifyDirection(), estimateDistance()'],
        ['src/display/ui_manager.h/.cpp', 'LVGL 显示管理器：6 个页面，高对比度无障碍主题（黑底黄字/白字，最小 18pt）', 'UIManager 类: begin(), switchPage(), setHighContrast()'],
        ['src/comm/wifi_manager.h/.cpp', '通信管理器：WiFi STA(10s超时自动重连) + MQTT(发布订阅) + BLE(GATT服务)', 'WiFiManager 类: begin(), mqttPublish(), beginBLE()'],
        ['src/system/state_machine.h/.cpp', '系统状态机：11 种状态 + 统一事件路由（旋钮/按键/语音） + 5 分钟自动休眠', 'StateMachine 类: onKnobRotate(), onPressGesture(), transitionTo()'],
        ['platformio.ini', 'PlatformIO 项目配置：双环境(ESP32-P4 + ESP32-S3)，依赖库声明，编译宏', '-'],
        ['partitions.csv', '分区表：nvs/otadata/phy_init/factory/ota_0/ota_1/spiffs(3.9MB)', '-'],
        ['data/voices.json', '语音提示词库：67 条中文语音，覆盖系统/设备/摄像头/紧急/通话 5 大类', '-'],
    ]
)

doc.add_heading('3.3 FreeRTOS 任务调度', level=2)
add_para('系统采用双核非对称多任务架构：Core 0 负责高频实时控制（FOC 1kHz），Core 1 负责应用层处理。')

add_table(
    ['任务名称', '绑定核心', '执行周期', '优先级', '栈大小', '职责'],
    [
        ['taskFOControl', 'Core 0', '1ms (1kHz)', '5 (最高)', '8KB', 'AS5047P 编码器读取 → FOC 电流/速度/位置环迭代 → SVPWM 输出 → 触觉力矩叠加'],
        ['taskSensorRead', 'Core 0', '10ms (100Hz)', '4', '4KB', 'HX711 压力传感器读取 → 压力等级判定 → 手势状态机(短按/长按/双击) → 压力自适应触觉'],
        ['taskDisplayUI', 'Core 1', '30ms (33Hz)', '1', '6KB', 'LVGL 定时器 + 任务处理 → 状态栏更新(电池/WiFi/时间) → 页面渲染'],
        ['taskSmartHome', 'Core 1', '100ms', '2', '6KB', 'WiFi 断线重连 → MQTT 收发 → 设备在线检测 → OTA 状态检查'],
        ['taskAudioProcess', 'Core 1', '50ms', '3', '4KB', 'CX800 busy 检测 → 语音队列消费 → 优先级调度 → 消息出队发送'],
        ['taskCameraAI', 'Core 1', '500ms', '4', '8KB', '按状态执行 OCR 推理或障碍检测 → 结果格式化 → 语音朗读播报'],
        ['taskHeartbeat', 'Core 1', '1000ms', '0', '2KB', 'LED 闪烁 → 系统状态打印(角度/速度/模式) → 看门狗喂狗'],
    ]
)

doc.add_heading('3.4 核心算法：可编程力反馈', level=2)
add_para('可编程力反馈是本项目最核心的技术创新。通过在 FOC 力矩控制环路中叠加触觉效果算法，'
         '使旋钮产生与物理机械旋钮完全一致的触感，且所有触觉参数均可通过软件实时调整。')

doc.add_heading('3.4.1 FOC 控制架构', level=3)
add_para('采用经典的三级级联 PID 结构：')
add_para('  位置环 (P_angle) → 速度环 (PID_velocity) → 电流环 (PID_current_q/d) → SVPWM → TMC6300 → BLDC 电机')
add_para('位置环为纯 P 控制+斜坡限制，速度环和电流环为完整 PID，电流环分为 Q 轴（力矩分量）和 D 轴（励磁分量）独立控制。'
         '调制方式采用空间矢量 PWM（SpaceVectorPWM），相比正弦波调制电压利用率提高 15.5%。')

doc.add_heading('3.4.2 触觉效果叠加算法', level=3)
add_para('触觉反馈通过 computeHapticTorque() 函数实现，该函数根据当前触觉配置计算触觉力矩，'
         '然后叠加到 FOC 力矩环的目标力矩上：')

add_para('1. 档位吸附力矩（computeDetentTorque）：', bold=True)
add_para('   将连续角度映射到最近档位位置，计算偏离误差。在档位中心设置死区（deadband），'
         '死区内力矩为 0（提供稳定的"停住"感）。超出死区后，使用正弦函数产生平滑的恢复力矩，'
         '模拟磁力吸附效果。档位数量、强度、死区宽度均可配置。')

add_para('2. 粘滞阻尼力矩（computeDampingTorque）：', bold=True)
add_para('   力矩与旋转速度成正比且方向相反：τ = -v × k_damping。'
         '模拟高粘度液体中的搅拌感，适合音量调节、灯光亮度等无级控制场景。')

add_para('3. 软限位力矩（computeEndstopTorque）：', bold=True)
add_para('   在角度接近设定的上下限时，施加平方增长的抵抗扭矩：'
         'τ = penetration² × k_limit × I_max。软限位过渡区可配置，'
         '越靠近极限阻力越大，最终形成无法转动的"硬停止"感。')

add_para('4. 震动反馈力矩（computeVibrationTorque）：', bold=True)
add_para('   在力矩环上叠加 80Hz 正弦波：τ_vib = A × sin(2π × 80Hz × t)。'
         '由于 FOC 控制的带宽足够高（1kHz），电机本身即可作为振动执行器，无需额外振动马达。'
         '支持 7 种震动模式：持续、脉冲、渐强、渐弱、蜂鸣、SOS（三短三长三短）、心跳。')

doc.add_heading('3.4.3 触觉场景预设', level=3)
add_table(
    ['预设名称', '触觉模式', '档位数', '阻尼强度', '震动模式', '适用场景'],
    [
        ['VOLUME_CONTROL', '有级档位', '10档', '0.05', '无', '音量 0-100 调节，每档 10%'],
        ['TEMPERATURE_SET', '档位+限位', '16档', '0', '限位震动', '空调 16-32°C 设置，限位防止超出范围'],
        ['LIGHT_DIMMER', '粘滞阻尼', '∞无级', '0.10', '无', '灯光亮度连续调节'],
        ['MENU_NAVIGATION', '大档位+限位', '4档', '0', '边界震动', '菜单项选择，明确的开始/结束提示'],
        ['MEDIA_SEEK', '阻尼+轻档位', '30档', '0.20', '脉冲', '视频/音乐快进快退，轻档位提示位置'],
        ['ZOOM_CONTROL', '精细档位', '50档', '0', '无', '地图/图片缩放，高密度档位'],
        ['EMERGENCY', 'SOS震动', '-', '-', 'SOS模式', '紧急求助，全强度三短三长三短'],
        ['FREEMODE', '无效果', '-', '0', '无', '自由旋转，完全无阻力'],
    ]
)

doc.add_heading('3.5 压力感应与手势识别', level=2)
add_para('系统通过 HX711 24-bit 高精度 ADC 读取 4 个应变片组成的惠斯通电桥信号。'
         '压力值经过去皮（tare）校准后转为归一化值（0.0~1.0）。')

add_para('手势状态机识别逻辑：', bold=True)
add_para('• TOUCHING（轻触）：压力 > 触摸阈值（默认 1000 ADC）→ 手指接触旋钮')
add_para('• PRESSING（按压）：压力 > 按压阈值（默认 5000 ADC）→ 确认按压')
add_para('• PRESSED_HARD（重压）：压力 > 重压阈值（默认 30000 ADC）→ 强力按压')
add_para('')
add_para('释放时根据持续时间判定手势：')
add_para('• 短按（< 500ms）→ 确认/切换开关')
add_para('• 长按（> 800ms）→ 返回主页')
add_para('• 双击（两次短按间隔 < 400ms）→ 紧急模式')

doc.add_heading('3.6 语音反馈系统', level=2)
add_para('CX800 语音芯片通过 UART1 以 115200 bps 接收文本帧（格式：FD [LEN_H] [LEN_L] [CMD] [UTF8_TEXT] 00），'
         '自动合成为中文语音播报。系统实现了一个 4 级优先级消息队列：')

add_para('• EMERGENCY（紧急）：清空队列，立即打断当前播报 → 用于 SOS 告警、障碍物警告')
add_para('• HIGH（高优先级）：插入队首 → 用于操作确认、OCR 结果朗读')
add_para('• NORMAL（普通）：正常入队尾 → 用于设备状态播报、温度读数')
add_para('• LOW（低优先级）：队列满时丢弃 → 用于档位位置提示')

add_para('预置 67 条中文语音提示，涵盖系统启动/连接/电量、各模式切换、设备控制确认、OCR 识别结果、'
         '障碍物方向距离、紧急求助全过程、通话状态等全场景。')

doc.add_page_break()

# ============================================================
# 第四章 APP 设计
# ============================================================
doc.add_heading('第四章  手机 APP 设计', level=1)

doc.add_heading('4.1 技术选型', level=2)
add_para('APP 采用 PWA（Progressive Web App）架构，基于纯 HTML5 + CSS3 + JavaScript 实现。'
         '相比原生 APP，PWA 具有以下优势：')
add_para('• 零安装：手机浏览器打开即可使用，无需下载 Expo Go 或安装 APK')
add_para('• 跨平台：Android/iOS/PC 全平台一致体验')
add_para('• 可安装：浏览器菜单 → "添加到主屏幕" → 桌面生成图标，像原生 APP 一样无地址栏运行')
add_para('• 离线可用：Service Worker 缓存核心文件，断网也能打开基础功能')
add_para('• 自动更新：连接网络时自动获取最新版本，无需手动更新')

doc.add_heading('4.2 项目结构', level=2)
add_table(
    ['文件', '行数', '功能说明'],
    [
        ['index.html', '~640 行', '完整 APP 的 HTML 结构 + CSS 无障碍主题 + JavaScript 业务逻辑'],
        ['manifest.json', '~33 行', 'PWA 清单：应用名/图标/主题色/桌面快捷方式/快捷入口'],
        ['sw.js', '~33 行', 'Service Worker：安装预缓存 → 激活清理旧版本 → 抓取策略(缓存优先回退网络)'],
    ]
)

doc.add_heading('4.3 五大功能页面', level=2)

doc.add_heading('4.3.1 主页（Home）', level=3)
add_para('• 状态栏：显示蓝牙连接状态（绿点+已连接/灰点+未连接）和电池电量百分比')
add_para('• 快捷设备控制：灯光/空调/音乐的开关卡片，点击直接切换，卡片 border 变色+语音确认')
add_para('• 语音指令输入：长按区域触发 Web Speech API 语音识别，支持"开灯""空调 26 度""播放音乐"等')
add_para('• 功能菜单：4 个大按钮——智能家居、智能识别、紧急求助、设置，每个按钮有明确的 ARIA 无障碍标签')

doc.add_heading('4.3.2 智能家居（Devices）', level=3)
add_para('• 6 类设备控制：灯光(开关/亮度)、空调(开关/温度/模式)、电视(开关/音量)、音乐(播放/暂停)、窗帘(开/关)、风扇(开关/风速)')
add_para('• 每类设备一张大卡片：emoji 图标 + 设备名 + 状态描述 + 开关指示圆点，完整的 talkback 朗读')
add_para('• 3 种场景模式：回家(开灯+空调26°C+开窗帘)、离家(关所有设备)、睡眠(关灯+关电视+空调静音)')

doc.add_heading('4.3.3 智能识别（Camera）', level=3)
add_para('• OCR 文字识别：调用后置摄像头 → 拍照 → TFLite/云端识别 → 结果显示 + 语音朗读')
add_para('• 4 种识别模式：药品说明、菜单识别、路牌识别、通用文字')
add_para('• 障碍物检测：持续开启摄像头 → 实时检测 → 发现障碍物立即语音+震动告警（"前方 150 厘米有障碍物"）')
add_para('• "重新朗读"按钮：OCR 结果保存后可反复听取')

doc.add_heading('4.3.4 紧急求助（Emergency）', level=3)
add_para('• 大红色脉冲动画按钮（200×200px 圆形）→ 点击后 3 秒倒计时 → 期间可取消')
add_para('• 倒计时每秒语音播报 + 震动提醒')
add_para('• 倒计时归零：持续震动 + 语音"紧急求助已发送" + GPS 位置获取 + 自动跳转拨号 110')
add_para('• 取消操作：点击取消按钮或旋转实体旋钮')

doc.add_heading('4.3.5 设置（Settings）', level=3)
add_para('• 蓝牙连接管理：搜索/连接/断开智能旋钮，大按钮 + 连接状态显示')
add_para('• 语音参数：音量 0-15、语速 -3~+3')
add_para('• 触觉反馈强度：微弱/轻/适中/强/最强')
add_para('• 高对比度模式：始终开启')
add_para('• 自动重连开关')
add_para('• 关于信息：版本号 + 功能简介')

doc.add_heading('4.4 无障碍设计', level=2)
add_para('APP 的每一项设计都遵循 WCAG 2.1 AA/AAA 无障碍标准：')

add_table(
    ['设计要素', '实现方式', '对应标准'],
    [
        ['颜色对比度', '黑底(#000000) + 金字(#FFD700) + 白字(#FFFFFF)，对比度均 > 7:1', 'WCAG AAA'],
        ['最小字号', '正文 18sp，按钮 20sp，标题 28sp，辅助文字 14sp', 'WCAG AA (≥14sp)'],
        ['最小触摸目标', '按钮 64dp，卡片 72dp，所有可点击元素 ≥ 48dp', 'WCAG 2.1 2.5.5'],
        ['读屏器支持', '所有元素设置 aria-label / aria-role / aria-checked / aria-live 属性', 'ARIA 1.2'],
        ['语音反馈', '所有操作通过 Web Speech API 中文 TTS 语音确认', '自有实现'],
        ['触觉反馈', '点击通过 Vibration API 震动，紧急模式 500ms 脉冲震动', '自有实现'],
        ['键盘导航', '所有按钮支持 focus-visible 高亮(3px 金色边框)', 'WCAG 2.4.7'],
        ['语义结构', '使用 header/main/nav 语义标签 + heading 层级(1-2)', 'WCAG 1.3.1'],
    ]
)

doc.add_heading('4.5 APP 与固件的通信', level=2)
add_para('APP 通过 BLE（蓝牙低功耗）与智能旋钮通信，使用自定义 GATT 服务和特征值：')

add_table(
    ['Service / Characteristic', 'UUID', '方向', '数据内容'],
    [
        ['SmartKnob Service', '4fafc201-1fb5-459e-8fcc-c5c9c331914b', '-', '主服务 UUID'],
        ['DEVICE_STATE', '...b26a8', '旋钮→APP', '设备状态上报：灯光/空调/TV/音乐 的开关、亮度、温度等 JSON'],
        ['KNOB_EVENT', '...b26a9', '旋钮→APP', '旋钮事件：旋转角度(rad)、速度(rad/s)、按压手势(短按/长按/双击)'],
        ['VOICE_COMMAND', '...b26aa', 'APP→旋钮', '语音命令文本：APP 语音识别结果下发到旋钮执行'],
        ['EMERGENCY', '...b26ab', 'APP↔旋钮', '紧急求助双向：APP 触发或旋钮触发，携带 GPS 坐标和联系人'],
    ]
)

doc.add_page_break()

# ============================================================
# 第五章 固件核心代码节选
# ============================================================
doc.add_heading('第五章  固件核心代码节选', level=1)

doc.add_heading('5.1 FOC 档位吸附力矩计算 (foc_controller.cpp)', level=2)
add_para('以下代码实现了旋钮旋转时的"咔哒"档位手感，是触觉反馈的核心算法：')
code_block = '''float FOCController::computeDetentTorque(float angle) {
    if (detent_count_ <= 0) return 0;
    // 计算档位间距
    float detent_angle = TWO_PI / detent_count_;
    float normalized = fmod(angle, TWO_PI);
    if (normalized < 0) normalized += TWO_PI;
    // 找到最近的档位位置
    int nearest = round(normalized / detent_angle);
    float detent_position = nearest * detent_angle;
    float error = normalized - detent_position;
    // 档位中心死区：在此区域内力矩为 0
    float deadband = detent_angle * HAPTIC_DETENT_WIDTH;
    float torque = 0;
    if (fabs(error) > deadband / 2) {
        // 超出死区 → 施加正弦恢复力矩，模拟磁力吸附效果
        float direction = (error > 0) ? -1.0f : 1.0f;
        float distance = fabs(error) - deadband / 2;
        torque = direction * detent_strength_ * MOTOR_CURRENT_LIMIT
                 * sinf(distance / (detent_angle / 2) * PI);
    }
    return torque;
}'''
add_code_block(code_block)

doc.add_heading('5.2 按压手势识别 (hx711.cpp)', level=2)
add_para('以下代码实现了无需视觉的按压手势识别状态机：')
code_block = '''void HX711::update() {
    getValue(); getPressureNormalized();
    uint32_t now = millis();
    PressState prev_state = press_state_;
    // 三档压力判定
    if (current_value_ > threshold_hard_)      press_state_ = PRESSED_HARD;
    else if (current_value_ > threshold_press_) press_state_ = PRESSING;
    else if (current_value_ > threshold_touch_) press_state_ = TOUCHING;
    else press_state_ = RELEASED;
    // 手势识别
    if (prev_state == RELEASED && press_state_ >= PRESSING)
        press_start_ms_ = now;  // 开始计时
    if (prev_state >= PRESSING && press_state_ == RELEASED) {
        uint32_t duration = now - press_start_ms_;
        if (duration < 500) last_gesture_ = SHORT_PRESS;
        else if (duration > 800) last_gesture_ = LONG_PRESS;
        gesture_consumed_ = false;
    }
}'''
add_code_block(code_block)

doc.add_heading('5.3 系统状态机事件路由 (state_machine.cpp)', level=2)
add_para('以下代码展示了旋转事件如何分发到不同控制目标：')
code_block = '''void StateMachine::onKnobRotate(float delta_angle, float velocity) {
    accumulated_angle_ += delta_angle;
    switch (current_state_) {
        case SystemState::LIGHT_CONTROL:
            // 连续调节亮度
            if (fabs(accumulated_angle_) > 0.02f) {
                int delta = (accumulated_angle_ > 0) ? 1 : -1;
                accumulated_angle_ = 0;
                updateControlValue(delta);
            }
            break;
        case SystemState::AC_CONTROL:
            handleRotationForState(delta_angle, velocity);
            break;
        // ...
    }
}'''
add_code_block(code_block)

doc.add_page_break()

# ============================================================
# 第六章 制作与调试
# ============================================================
doc.add_heading('第六章  制作与调试指南', level=1)

doc.add_heading('6.1 PCB 制板要求', level=2)
add_para('• 主控板：FR-4，板厚 1.0mm，4 层板，建议焊盘表面沉金处理（适合手工焊接）')
add_para('• 下载音频板：FR-4，板厚 1.0mm，2 层板')
add_para('• 屏幕转接板：FR-4，板厚 1.0mm，2 层板')

doc.add_heading('6.2 焊接注意事项', level=2)
add_para('优先手工焊接难度排序（从难到易）：')
add_para('1. USB Type-C 座子（24 引脚，0.5mm 间距）→ 建议使用热风枪 + 锡膏')
add_para('2. TMC6300 QFN 封装（底部散热焊盘）→ 先在焊盘上锡，热风枪吹融后放置芯片')
add_para('3. ESP32-S3 模块（邮票孔/排针）→ 先在 PCB 上焊排母，模块插上，避免直接焊接')
add_para('4. 0402 电容电阻（约 1mm × 0.5mm）→ 用镊子+细尖烙铁头，先在一边焊盘上锡定位')
add_para('5. 焊接完成后务必用万用表蜂鸣档检测 VBUS-GND 和 3.3V-GND 是否短路')

doc.add_heading('6.3 上电测试流程', level=2)
add_para('1. 万用表蜂鸣档测 USB VBUS-GND、3.3V-GND，确认无短路')
add_para('2. 用 5V/1A 旧充电头供电（不要直接用电脑 USB），手指摸各芯片确认无异常发热')
add_para('3. 确认不发烫后，通过 USB Hub 中转连接电脑（保护电脑 USB 口）')
add_para('4. 安装 CH340 驱动 → 设备管理器确认 COM 口出现')
add_para('5. 如果板载 USB 不通，使用 USB-TTL 模块直连 ESP32 GPIO43/44 烧录')
add_para('6. 烧录命令：按住 BOOT → 按 EN → 松开 BOOT → pio run -e esp32s3 -t upload')

doc.add_heading('6.4 固件烧录命令', level=2)
add_para('使用 PlatformIO 命令行：')
add_code_block('cd D:\\\\嵌赛\\\\firmware\npio run -e esp32s3 -t upload    # ESP32-S3 版本\npio run -e esp32p4 -t upload    # ESP32-P4 版本\npio device monitor -b 115200     # 串口监视')

doc.add_heading('6.5 APP 部署', level=2)
add_para('APP 为 PWA 纯静态网页，无需编译。部署方式：')
add_para('• 本地测试：cd D:\\\\嵌赛\\\\SmartKnobPWA && python -m http.server 8080')
add_para('• 局域网访问：手机浏览器打开 http://[电脑IP]:8080')
add_para('• 添加到桌面：浏览器菜单 → "添加到主屏幕"')
add_para('• 生产部署：将 index.html/manifest.json/sw.js 上传到任意静态服务器（Nginx/GitHub Pages/Vercel）')

doc.add_page_break()

# ============================================================
# 第七章 功能验证清单
# ============================================================
doc.add_heading('第七章  功能验证清单', level=1)

add_table(
    ['序号', '功能模块', '验证项', '预期结果', '状态'],
    [
        ['1', 'FOC电机控制', '上电后电机使能，旋钮旋转有阻尼感', '手转旋钮能感受到电流产生的阻力', '待测'],
        ['2', '档位触觉', '切换到有级模式(12档)，旋转旋钮', '每档有明确的"咔哒"吸附感，共12个停止位', '待测'],
        ['3', '阻尼触觉', '切换到阻尼模式，快速旋转旋钮', '旋转越快阻力越大，像在蜂蜜中搅拌', '待测'],
        ['4', '限位触觉', '设置角度范围 -90°~90°，旋转超过范围', '接近边界时阻力渐增，超出后无法继续转动', '待测'],
        ['5', '震动反馈', '触发震动效果（80Hz，500ms）', '旋钮产生明显的振动感，类似手机震动', '待测'],
        ['6', '按压检测', '用手指按压旋钮顶面', '检测到短按/长按/双击三种手势', '待测'],
        ['7', '语音播报', '系统启动后等待播报', '听到"系统启动完成，智能旋钮已就绪"', '待测'],
        ['8', '温度播报', '旋转旋钮调节空调温度', '每次温度变化都有语音朗读"当前温度XX度"', '待测'],
        ['9', 'WiFi连接', '上电后等待WiFi连接', '语音播报"WiFi已连接"', '待测'],
        ['10', '灯光控制', 'APP点击灯光卡片或语音"开灯"', '灯光状态变为"已开启"，语音确认', '待测'],
        ['11', '空调控制', '旋转旋钮调节空调温度', '温度值变化+语音播报，MQTT发布命令', '待测'],
        ['12', '音乐控制', 'APP点击播放/暂停', '语音播报"开始播放"/"暂停"', '待测'],
        ['13', '回家场景', '语音命令"回家"或APP点击回家', '灯光打开+空调26°C+窗帘打开，语音总结', '待测'],
        ['14', 'OCR文字识别', '摄像头对准药品说明，点击识别', '识别出文字内容并语音朗读', '待测'],
        ['15', '障碍物检测', '开启障碍检测模式，在摄像头前放置物体', '检测到障碍物→语音告警"前方X厘米有障碍物"', '待测'],
        ['16', '紧急求助', '双击旋钮或APP点击紧急按钮', '3秒倒计时→SOS震动→语音"求助已发送"→跳转拨号110', '待测'],
        ['17', '蓝牙连接', 'APP搜索并连接旋钮', 'APP显示"已连接"，BATT电量显示', '待测'],
        ['18', '语音命令', 'APP长按语音区说"开灯"', '识别成功→灯光打开→语音确认', '待测'],
    ]
)

doc.add_page_break()

# ============================================================
# 附录
# ============================================================
doc.add_heading('附录', level=1)

doc.add_heading('A. 术语表', level=2)
add_table(
    ['缩写', '全称', '说明'],
    [
        ['FOC', 'Field-Oriented Control', '磁场定向控制，一种高性能无刷电机控制算法'],
        ['SVPWM', 'Space Vector PWM', '空间矢量脉冲宽度调制，电压利用率比正弦波高 15.5%'],
        ['PID', 'Proportional-Integral-Derivative', '比例-积分-微分控制器，工业控制最常用的闭环算法'],
        ['BLE', 'Bluetooth Low Energy', '蓝牙低功耗，用于手机与旋钮的近场通信'],
        ['MQTT', 'Message Queuing Telemetry Transport', '轻量级物联网消息协议，用于智能家居设备控制'],
        ['PWA', 'Progressive Web App', '渐进式网页应用，可在浏览器运行并可添加到桌面'],
        ['OCR', 'Optical Character Recognition', '光学字符识别，从图像中提取文字'],
        ['TTS', 'Text-to-Speech', '文字转语音，将文本合成为人声朗读'],
        ['ARIA', 'Accessible Rich Internet Applications', 'W3C 无障碍标准，使网页可被读屏器正确解读'],
        ['SSD', 'Single Shot MultiBox Detector', '单次检测器，一种实时目标检测深度学习模型'],
        ['DVP', 'Digital Video Port', '数字视频接口，摄像头并行数据传输接口'],
        ['LVGL', 'Light and Versatile Graphics Library', '轻量级嵌入式图形库'],
    ]
)

doc.add_heading('B. 参考资源', level=2)
add_para('• SmartKnob 原版项目：https://github.com/scottbez1/smartknob')
add_para('• SimpleFOC 库文档：https://docs.simplefoc.com')
add_para('• AS5047P 数据手册：AMS (ams-osram.com)')
add_para('• TMC6300 数据手册：Trinamic / Analog Devices')
add_para('• WCAG 2.1 无障碍标准：https://www.w3.org/TR/WCAG21/')
add_para('• ARIA Authoring Practices：https://www.w3.org/WAI/ARIA/apg/')
add_para('• ESP32-S3 技术参考手册：Espressif Systems')
add_para('• PlatformIO 文档：https://docs.platformio.org')

doc.add_heading('C. 文件清单', level=2)
add_para('固件源代码文件（24 个源文件）：')
for fn in sorted(firmware_files.keys()):
    add_para(f'  • firmware/{fn}', size=9)

add_para('')
add_para('PWA APP 文件（3 个文件）：')
for fn in sorted(pwa_files.keys()):
    add_para(f'  • SmartKnobPWA/{fn}', size=9)

add_para('')
add_para('设计文件：')
add_para('  • ProPrj_FOC触感反馈智能旋钮_2026-07-08.epro2（EasyEDA Pro 项目文件）')
add_para('  • FOC_智能旋钮_设计文件.html（原理图/PCB 可读导出）')
add_para('  • design_data.json（结构化设计数据）')

# ============================================================
# 保存
# ============================================================
output_path = 'D:/嵌赛/文档.docx'
doc.save(output_path)
print(f'\n文档已保存到: {output_path}')
print(f'文件大小: {os.path.getsize(output_path) / 1024:.1f} KB')
print('完成!')
