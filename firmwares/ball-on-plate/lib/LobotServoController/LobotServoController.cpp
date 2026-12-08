/******************************************************
 * FileName:      LobotServoController.cpp
 ** Company:       乐幻索尔
 * Date:           2016/07/02  16:53
 * Description:   Lobot servo controller secondary development library
 *****************************************************/

#include "LobotServoController.h"

#define GET_LOW_BYTE(A) (uint8_t)((A))
#define GET_HIGH_BYTE(A) (uint8_t)((A) >> 8)
#define BYTE_TO_HW(A, B) ((((uint16_t)(A)) << 8) | (uint8_t)(B))

LobotServoController::LobotServoController()
{
	numOfActinGroupRunning = 0xFF;
	actionGroupRunTimes = 0;
	isRunning = false;
	batteryVoltage = 0;
#if defined(__AVR_ATmega32U4__)
	SerialX = &Serial1;
#else
	SerialX = &Serial;
#endif
}

LobotServoController::LobotServoController(HardwareSerial &A)
{
	numOfActinGroupRunning = 0xFF;
	actionGroupRunTimes = 0;
	isRunning = false;
	batteryVoltage = 0;
	SerialX = &A;
}

LobotServoController::~LobotServoController()
{
}

void LobotServoController::moveServo(uint8_t servoID, uint16_t Position, uint16_t Time)
{
	uint8_t buf[11];
	if (servoID > 31 || !(Time > 0)) {
		return;
	}
	buf[0] = FRAME_HEADER;
	buf[1] = FRAME_HEADER;
	buf[2] = 8;
	buf[3] = CMD_SERVO_MOVE;
	buf[4] = 1;
	buf[5] = GET_LOW_BYTE(Time);
	buf[6] = GET_HIGH_BYTE(Time);
	buf[7] = servoID;
	buf[8] = GET_LOW_BYTE(Position);
	buf[9] = GET_HIGH_BYTE(Position);

	SerialX->write(buf, 10);
}

void LobotServoController::moveServos(LobotServo servos[], uint8_t Num, uint16_t Time)
{
	uint8_t buf[103];
	if (Num < 1 || Num > 32 || !(Time > 0)) {
		return;
	}
	buf[0] = FRAME_HEADER;
	buf[1] = FRAME_HEADER;
	buf[2] = Num * 3 + 5;
	buf[3] = CMD_SERVO_MOVE;
	buf[4] = Num;
	buf[5] = GET_LOW_BYTE(Time);
	buf[6] = GET_HIGH_BYTE(Time);
	uint8_t index = 7;
	for (uint8_t i = 0; i < Num; i++) {
		buf[index++] = servos[i].ID;
		buf[index++] = GET_LOW_BYTE(servos[i].Position);
		buf[index++] = GET_HIGH_BYTE(servos[i].Position);
	}
	SerialX->write(buf, buf[2] + 2);
}

void LobotServoController::moveServos(uint8_t Num, uint16_t Time, ...)
{
	uint8_t buf[128];

	if (Num < 1 || Num > 32 || !(Time > 0)) {
		return;
	}

	va_list arg_ptr;
	va_start(arg_ptr, Time);
	buf[0] = FRAME_HEADER;
	buf[1] = FRAME_HEADER;
	buf[2] = Num * 3 + 5;
	buf[3] = CMD_SERVO_MOVE;
	buf[4] = Num;
	buf[5] = GET_LOW_BYTE(Time);
	buf[6] = GET_HIGH_BYTE(Time);
	uint8_t index = 7;
	for (uint8_t i = 0; i < Num; i++) {
		uint16_t tmp = (uint16_t)va_arg(arg_ptr, int);
		buf[index++] = GET_LOW_BYTE(tmp);
		uint16_t pos = (uint16_t)va_arg(arg_ptr, int);
		buf[index++] = GET_LOW_BYTE(pos);
		buf[index++] = GET_HIGH_BYTE(pos);
	}
	va_end(arg_ptr);
	SerialX->write(buf, buf[2] + 2);
}

void LobotServoController::runActionGroup(uint8_t numOfAction, uint16_t Times)
{
	uint8_t buf[7];
	buf[0] = FRAME_HEADER;
	buf[1] = FRAME_HEADER;
	buf[2] = 5;
	buf[3] = CMD_ACTION_GROUP_RUN;
	buf[4] = numOfAction;
	buf[5] = GET_LOW_BYTE(Times);
	buf[6] = GET_HIGH_BYTE(Times);
	SerialX->write(buf, 7);
}

void LobotServoController::stopActionGroup(void)
{
	uint8_t buf[4];
	buf[0] = FRAME_HEADER;
	buf[1] = FRAME_HEADER;
	buf[2] = 2;
	buf[3] = CMD_ACTION_GROUP_STOP;

	SerialX->write(buf, 4);
}

void LobotServoController::setActionGroupSpeed(uint8_t numOfAction, uint16_t Speed)
{
	uint8_t buf[7];
	buf[0] = FRAME_HEADER;
	buf[1] = FRAME_HEADER;
	buf[2] = 5;
	buf[3] = CMD_ACTION_GROUP_SPEED;
	buf[4] = numOfAction;
	buf[5] = GET_LOW_BYTE(Speed);
	buf[6] = GET_HIGH_BYTE(Speed);

	SerialX->write(buf, 7);
}

void LobotServoController::setAllActionGroupSpeed(uint16_t Speed)
{
	setActionGroupSpeed(0xFF, Speed);
}

void LobotServoController::getBatteryVoltage()
{
	uint8_t buf[4];
	buf[0] = FRAME_HEADER;
	buf[1] = FRAME_HEADER;
	buf[2] = 2;
	buf[3] = CMD_GET_BATTERY_VOLTAGE;

	SerialX->write(buf, 4);
}

void LobotServoController::setServoUnload(uint8_t numOfServos, ...)
{
  uint8_t buf[128];

  if (numOfServos < 1 || numOfServos > 32) {
    return;
  }

  va_list arg_ptr;
  va_start(arg_ptr, numOfServos);
  buf[0] = FRAME_HEADER;
  buf[1] = FRAME_HEADER;
  buf[2] = numOfServos + 3;
  buf[3] = CMD_MULT_SERVO_UNLOAD;
  buf[4] = numOfServos;

  uint8_t index = 5;
  for (uint8_t i = 0; i < numOfServos; i++) {
     uint16_t getId = (uint16_t)va_arg(arg_ptr, int);
     buf[index++] = GET_LOW_BYTE(getId);
  }
  va_end(arg_ptr);
  SerialX->write(buf, buf[2] + 2);
}

uint8_t LobotServoController::getServosPos(uint8_t numOfServos, ...)
{
  uint8_t buf[128];

  if (numOfServos < 1 || numOfServos > 32) {
    return 0;
  }

  va_list arg_ptr;
  va_start(arg_ptr, numOfServos);
  buf[0] = FRAME_HEADER;
  buf[1] = FRAME_HEADER;
  buf[2] = numOfServos + 3;
  buf[3] = CMD_MULT_SERVO_POS_READ;
  buf[4] = numOfServos;

  uint8_t index = 5;
  for (uint8_t i = 0; i < numOfServos; i++) {
     uint16_t getId = (uint16_t)va_arg(arg_ptr, int);
     buf[index++] = GET_LOW_BYTE(getId);
  }
  va_end(arg_ptr);
  SerialX->write(buf, buf[2] + 2);
  return 1;
}

void LobotServoController::receiveHandle()
{
	uint8_t buf[16];
	static uint8_t len = 0;
	static uint8_t getHeader = 0;
	if (!SerialX->available())
		return;
	do {
		switch (getHeader) {
		case 0:
			if (SerialX->read() == FRAME_HEADER)
				getHeader = 1;
			break;
		case 1:
			if (SerialX->read() == FRAME_HEADER)
				getHeader = 2;
			else
				getHeader = 0;
			break;
		case 2:
			len = SerialX->read();
			getHeader = 3;
			break;
		case 3:
			if (SerialX->readBytes(buf, len - 1) > 0)
				getHeader = 4;
			else{
				len = 0;
				getHeader = 0;
				break;
			}
		case 4:
			switch (buf[0]) {
			case BATTERY_VOLTAGE:
				batteryVoltage = BYTE_TO_HW(buf[2], buf[1]);
				break;
			case ACTION_GROUP_RUNNING:
				numOfActinGroupRunning = buf[1];
				actionGroupRunTimes = BYTE_TO_HW(buf[3], buf[2]);
				isRunning = true;
				break;
			case ACTION_GROUP_STOPPED:
			case ACTION_GROUP_COMPLETE:
				isRunning = false;
				numOfActinGroupRunning = 0xFF;
				actionGroupRunTimes = 0;
				break;
			case CMD_MULT_SERVO_POS_READ:
				for(int i=2,j=0;i<buf[1]*3+2;i+=3)
				{
					servosPos[j++] = buf[i];
					servosPos[j++] = BYTE_TO_HW(buf[i+2], buf[i+1]);
				}
				break;
			default:
				break;
			}
		default:
			len = 0;
			getHeader = 0;
			break;
		}
	} while (SerialX->available());
}
