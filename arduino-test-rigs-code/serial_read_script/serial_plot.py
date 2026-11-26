# loads a csv if applicable
# plots incoming live serial data
# saves data to a csv 
import serial
import csv
import os
import pandas as pd

serialPort = 'COM6' # to check on Arduino IDE, check Tools > Port once the board is plugged in

# should match the following with the arduino code
baudRate = 115200 
timeoutPeriod = 0.1 # 1/timeout is the frequency at which the port is read

# file name of csv
filename = 'test.csv'
# number of columns in the csv
csvColumnSize = 4
# the format of the csv file will currently be: Time,Temperature,Entrance Pressure,Exit Pressure
csvHeader = ['Time','Temperature','Entrance Pressure','Exit Pressure']


def readserial(comport, baudrate):
    ser = serial.Serial(comport, baudrate, timeout=timeoutPeriod)

    # by this point the file should already exist so we are appending to the file
    with open(filename, 'a', newline='') as csvfile:
        csvwriter = csv.writer(csvfile, delimiter=',',
                                quotechar='|', quoting=csv.QUOTE_MINIMAL)

        while True:
            # assume the input format is <data>,<data>,<data>,<data> (ie. comma delimited no spaces)
            data = ser.readline().decode().strip().replace(" ","").split(",")
            # only write to csv if the data sent is valid
            if data and (len(data) == csvColumnSize): 
                print(data) # for debugging purposes only
                csvwriter.writerow(data)         

    
def create_csv_header():
    with open(filename, 'w', newline='') as csvfile:
        csvwriter = csv.writer(csvfile, delimiter=',',
                                        quotechar='|', quoting=csv.QUOTE_MINIMAL)
        csvwriter.writerow(csvHeader)

if __name__ == '__main__':
    # load a csv file for data if applicable 

    # locate csv file, if it does not exist, create a header for the csv
    if not (os.path.isfile(filename)):
        print("csv file does not exist; creating header")
        create_csv_header()
    else:
        # does not take into account that the csv may exist with NO header
        print("csv file already exists, appending to file")



    readserial(serialPort, baudRate)

