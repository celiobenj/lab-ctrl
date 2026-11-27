/******************************************************
* FileName:      LobotServoController.h
* Company:       乐幻索尔
* Date:          2016/07/02  16:53
* Description:   Macro definitions, classes, etc. for Lobot servo control board secondary development library
*****************************************************/

#ifndef LOBOTSERVOCONTROLLER_H
#define LOBOTSERVOCONTROLLER_H

#include <Arduino.h>

#define FRAME_HEADER            0x55   //Frame header
#define CMD_SERVO_MOVE          0x03   //Servo move command
#define CMD_ACTION_GROUP_RUN    0x06   //Run action group command
#define CMD_ACTION_GROUP_STOP   0x07   //Stop action group command
#define CMD_ACTION_GROUP_SPEED  0x0B   //Set action group speed command
#define CMD_GET_BATTERY_VOLTAGE 0x0F   //Get battery voltage command
#define CMD_MULT_SERVO_UNLOAD   0x14   //Multiple servos power-off command
#define CMD_MULT_SERVO_POS_READ 0x15   //Read angles of multiple servos command

#define BATTERY_VOLTAGE       0x0F  //Battery voltage
#define ACTION_GROUP_RUNNING  0x06  //Action group is running
#define ACTION_GROUP_STOPPED  0x07  //Action group stopped
#define ACTION_GROUP_COMPLETE 0x08  //Action group completed

struct LobotServo {
  uint8_t  ID;
  uint16_t Position;
};

class LobotServoController {
  public:
    LobotServoController();
    LobotServoController(HardwareSerial &A);
    ~LobotServoController();

    void moveServo(uint8_t servoID, uint16_t Position, uint16_t Time);
    void moveServos(LobotServo servos[], uint8_t Num, uint16_t Time);
    void moveServos(uint8_t Num,uint16_t Time, ...);
    void runActionGroup(uint8_t NumOfAction, uint16_t Times);
    void stopActionGroup(void);
    void setActionGroupSpeed(uint8_t NumOfAction, uint16_t Speed);
    void setAllActionGroupSpeed(uint16_t Speed);
    void setServoUnload(uint8_t numOfServos, ...);
    byte getServosPos(uint8_t numOfServos, ...);

    int LobotSerialServoReceiveHandle(byte *ret);
    
    void getBatteryVoltage(void);
    void receiveHandle(void);

  public:
    uint8_t  numOfActinGroupRunning;
    uint16_t actionGroupRunTimes;
    bool isRunning;
    uint16_t batteryVoltage;
    int servosPos[128];

    HardwareSerial *SerialX;
};
#endif
