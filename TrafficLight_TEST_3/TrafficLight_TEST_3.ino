// ============================================================
// 实验三：简易交通灯（在你的代码基础上修改）
// 保留你的部分：红灯4 / 黄灯5 / 绿灯6，红5s→绿5s→黄2s，
//              数码管只显示倒计时数字
// 新增部分：
//  1. 数码管库改为老师版 TM1637（实验二同款，已安装）
//  2. 串口输出（9600）：启动信息和紧急事件都打印
//  3. 中断紧急控制：导线一端插引脚2，另一端接 GND
//     插入 → 紧急模式：红灯常亮、数码管 0000、串口报警
//     拔出 → 恢复正常，从红灯重新开始循环
// 接线：
//   红LED→4  黄LED→5  绿LED→6（各串220Ω电阻到GND）
//   TM1637: VCC→5V  GND→GND  CLK→10  DIO→9
//   紧急导线：引脚2 ↔ GND（另一头平时悬空）
// ============================================================
#include <TM1637.h>

// LED引脚
const int RED_LED = 4;
const int YELLOW_LED = 5;
const int GREEN_LED = 6;

// 数码管引脚
const int CLK = 10;
const int DIO = 9;

// 紧急控制引脚（UNO 外部中断 0）
const int EMERGENCY_PIN = 2;

// 本组组号
const int GROUP_NUMBER = 3;

// 创建数码管对象
TM1637 tm1637(CLK, DIO);

volatile bool intFlag = false;      // 中断标志：引脚电平发生变化
unsigned long lastEdge = 0;         // 最近一次中断的时间（去抖用）
bool emergencyMode = false;         // 是否处于紧急模式

// ---- 中断服务函数：只置标志（中断里 delay() 不工作） ----
void emergencyISR() {
  intFlag = true;
}

// ---- 数码管显示倒计时（数字靠右，其余位熄灭） ----
void showCountdown(int s) {
  tm1637.display(0, 0x7f);   // 0x7f = 该位熄灭
  tm1637.display(1, 0x7f);
  tm1637.display(2, s / 10);
  tm1637.display(3, s % 10);
}

// ---- 数码管显示 0000（紧急模式） ----
void showEmergencyDisplay() {
  tm1637.display(0, 0);
  tm1637.display(1, 0);
  tm1637.display(2, 0);
  tm1637.display(3, 0);
}

// ---- 处理紧急中断（40ms 去抖），返回当前是否紧急模式 ----
bool handleEmergency() {
  if (intFlag) {
    intFlag = false;
    lastEdge = millis();
  }
  if (lastEdge != 0 && millis() - lastEdge >= 40) {
    bool plugged = (digitalRead(EMERGENCY_PIN) == LOW); // 插入导线接GND → LOW
    if (plugged != emergencyMode) {
      emergencyMode = plugged;
      if (emergencyMode) {
        Serial.print("组号: ");
        Serial.print(GROUP_NUMBER);
        Serial.println(" 紧急模式！红灯停车");
      } else {
        Serial.print("组号: ");
        Serial.print(GROUP_NUMBER);
        Serial.println(" 恢复正常，交通灯重新运行");
      }
    }
    lastEdge = 0;
  }
  return emergencyMode;
}

// 交通灯运行函数
// 返回 true 表示正常走完；false 表示被紧急模式打断
bool runTrafficLight(int ledPin, int seconds)
{
  // 先关闭所有灯
  digitalWrite(RED_LED, LOW);
  digitalWrite(YELLOW_LED, LOW);
  digitalWrite(GREEN_LED, LOW);

  // 点亮指定颜色的灯
  digitalWrite(ledPin, HIGH);

  // 数码管倒计时
  for (int i = seconds; i >= 1; i--)
  {
    showCountdown(i);
    delay(1000);

    // 每秒检查一次紧急导线（拔插动作响应不超过 1 秒）
    if (handleEmergency()) {          // 触发紧急模式
      digitalWrite(RED_LED, HIGH);
      digitalWrite(YELLOW_LED, LOW);
      digitalWrite(GREEN_LED, LOW);
      while (handleEmergency()) {     // 红灯常亮+0000，等待拔出
        showEmergencyDisplay();
        delay(50);
      }
      digitalWrite(ledPin, LOW);
      return false;                   // 本阶段被打断，主循环重新从红灯开始
    }
  }

  // 关闭当前灯
  digitalWrite(ledPin, LOW);
  return true;
}

// 初始化
void setup()
{
  Serial.begin(9600);
  pinMode(RED_LED, OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(EMERGENCY_PIN, INPUT_PULLUP);   // 内部上拉：悬空为高，插导线接GND变低
  attachInterrupt(digitalPinToInterrupt(EMERGENCY_PIN), emergencyISR, CHANGE);

  // 初始化数码管
  tm1637.init();
  tm1637.set(BRIGHTEST);    // 最高亮度
  tm1637.point(POINT_OFF);  // 冒号不亮，只显示倒计时数字

  Serial.print("组号: ");
  Serial.println(GROUP_NUMBER);
  Serial.println("交通灯实验开始");
}

// 主循环
void loop()
{
  // 红灯5秒
  if (!runTrafficLight(RED_LED, 5)) return;   // 被紧急打断：重新从红灯开始

  // 绿灯5秒
  if (!runTrafficLight(GREEN_LED, 5)) return;

  // 黄灯2秒
  runTrafficLight(YELLOW_LED, 2);
}
