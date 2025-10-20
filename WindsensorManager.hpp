#include "Windsensor.hpp"
#include <modbus.h>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>
#include <version>

enum class Parity { NONE, EVEN, ODD };

#define DEVICE_ADDRESS_ADDRESS 0x20
#define DEVICE_ADDRESS_ADDRESS_SIZE 0x1

#define WIND_DATA_ADDRESS 0x0B
#define WIND_DATA_ADDRESS_SIZE 0x2

#define SENSOR_DATA_ADDRESS 0x00
#define SENSOR_DATA_ADDRESS_SIZE 0x13

#define TEMPERATURE_INDEX 0
#define HUMIDITY_INDEX 1
#define PRESSURE_INDEX 6
#define WIND_SPEED_INDEX 11
#define WIND_DIRECTION_INDEX 12

class WindsensorManager {
public:
  // Constructor with default parameters
  WindsensorManager(const std::string &port, unsigned int baud = 9600,
                    unsigned int data = 8, unsigned int stop = 1,
                    Parity par = Parity::NONE, unsigned int addr = 1);

  // Destructor to clean up Modbus context
  ~WindsensorManager() {
    if (modbusCtx) {
      modbus_close(modbusCtx);
      modbus_free(modbusCtx);
    }
  }

  /*
      Add a new sensor with the given address. Throws if a sensor with the same
      address already exists.
  */
  WindSensor addSensor(unsigned int addr) {
    if (sensors.find(addr) != sensors.end()) {
      throw std::runtime_error("Sensor with this address already exists");
    }
    WindSensor sensor(addr);
    sensors[addr] = sensor;
    return sensor;
  }

  /*
     Change the address of the given sensor. Updates the sensor's address and
     status. Throws if the new address is already in use or if the sensor is not
     connected.
 */
  void changeSensorAddress(WindSensor &sensor, unsigned int newAddr);

  /*
      Connect to the given sensor. Updates the sensor's status based on the
      connection result.
  */
  void connect(WindSensor &sensor);

  /*
      Read wind data from the given sensor. Returns a WindMeasurement struct.
      Throws if the sensor is not connected or if reading fails.
  */
  WindMeasurement readWindData(WindSensor &sensor);

  /*
      Scan for valid Modbus addresses by attempting to read from each address.
      Returns a vector of addresses that respond successfully.
      Range: 1-247 (valid Modbus RTU slave addresses)
  */
  std::vector<unsigned int> scanAddresses(unsigned int startAddr = 1,
                                          unsigned int endAddr = 247);

private:
  std::string serialPort;
  unsigned int baudRate;
  unsigned int dataBits;
  unsigned int stopBits;
  Parity parity;

  modbus_t *modbusCtx; // Pointer to modbus context

  std::unordered_map<unsigned int, WindSensor> sensors;

  auto checkSerialConnection(const WindSensor &sensor) -> void;
};
