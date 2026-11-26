from flask import Flask, request, jsonify

app = Flask(__name__)

@app.route('/api/data', methods=['POST'])
def receive_data():
    if request.is_json:
        data = request.get_json()
        print(f"Received data: {data}")
        
        # Access individual fields if needed
        sensor_val = data.get("sensor_val")
        
        # Respond back to ESP32 with HTTP 200 OK
        return jsonify({"status": "success", "received": sensor_val}), 200
    else:
        return jsonify({"status": "error", "message": "Expected JSON"}), 400

if __name__ == '__main__':
    # host='0.0.0.0' exposes the server to local network devices (ESP32)
    # port=5000 is the port the ESP32 will target
    app.run(host='0.0.0.0', port=5000, debug=True)