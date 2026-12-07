import datetime as dt
import matplotlib.pyplot as plt
import matplotlib.animation as animation
import math

# Create figure for plotting
fig = plt.figure()
ax = fig.add_subplot(1, 1, 1)
xs = []
ys = []

#dummy variable
def give_fake_data(t):
    return math.sin(2*math.pi*0.1*t);

# This function is called periodically from FuncAnimation
def animate(i, xs, ys):
    
    # Read temperature (Celsius) from TMP102
    temp_c = round(give_fake_data(animate.index), 2)
    animate.index += 1;

    # Add x and y to lists
    xs.append(dt.datetime.now().strftime('%H:%M:%S.%f'))
    ys.append(temp_c)

    # Limit x and y lists to 20 items
    xs = xs[-20:]
    ys = ys[-20:]

    # Draw x and y lists
    ax.clear()
    ax.plot(xs, ys)

    # Format plot
    plt.xticks(rotation=45, ha='right')
    plt.subplots_adjust(bottom=0.30)
    plt.title('title')
    plt.ylabel('Temperature (deg C)')

animate.index = 0

# Set up plot to call animate() function periodically
ani = animation.FuncAnimation(fig, animate, fargs=(xs, ys), interval=1000)
plt.show(block=False)

while True:
    userInput = input("type quit to leave: ")
    if(userInput == "quit"):
        print("quitting...")
        break




