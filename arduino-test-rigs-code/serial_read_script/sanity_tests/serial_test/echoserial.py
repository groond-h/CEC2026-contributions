# script taken from: https://forum.arduino.cc/t/using-python-to-read-and-process-serial-data-from-arduino/1059079
import serial

serialPort = 'COM6' 
baudRate = 115200

def readserial(comport, baudrate):

    ser = serial.Serial(comport, baudrate, timeout=0.1)         # 1/timeout is the frequency at which the port is read

    while True:
        data = ser.readline().decode().strip()
        if data:
            print(data)


if __name__ == '__main__':

    readserial(serialPort, baudRate)