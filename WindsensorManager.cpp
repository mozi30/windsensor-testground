#include "WindsensorManager.hpp"
#include <iostream>
#include <unistd.h>

const char parityMapper(Parity par) {
  switch (par) {
  case Parity::NONE:
    return 'N';
  case Parity::EVEN:
    return 'E';
  case Parity::ODD:
    return 'O';
  default:
    throw std::invalid_argument("Invalid parity option");
  }
}

// Convert variable-length array of hex values to base-10 integer
uint32_t hexArrayToInt(const uint16_t *hexArray, size_t length) {
  if (hexArray == nullptr || length == 0) {
    return 0;
  }

  uint32_t result = 0;

  // Process each 16-bit hex value in the array
  for (size_t i = 0; i < length; i++) {
    // Shift previous result left by 16 bits and add current hex value
    result = (result << 16) | hexArray[i];
  }

  return result;
}

// Overload for different input types (uint8_t array)
uint32_t hexArrayToInt(const uint8_t *hexArray, size_t length) {
  if (hexArray == nullptr || length == 0) {
    return 0;
  }

  uint32_t result = 0;

  // Process each 8-bit hex value in the array
  for (size_t i = 0; i < length; i++) {
    // Shift previous result left by 8 bits and add current hex value
    result = (result << 8) | hexArray[i];
  }

  return result;
}

WindsensorManager::WindsensorManager(const std::string &port, unsigned int baud,
                                     unsigned int data, unsigned int stop,
                                     Parity par, unsigned int addr)
    : serialPort(port), baudRate(baud), dataBits(data), stopBits(stop),
      parity(par), modbusCtx(nullptr) {
  auto ctx = modbus_new_rtu(port.c_str(), baud, parityMapper(par), data, stop);
  if (ctx == nullptr) {
    throw std::runtime_error("Failed to create Modbus context");
  }
  if (modbus_connect(ctx) == -1) {
    modbus_free(ctx);
    throw std::runtime_error("Failed to connect Modbus context");
  }
  this->modbusCtx = ctx;
  std::cout << "Initialized Modbus RTU on port " << port << std::endl;
}

auto WindsensorManager::connect(WindSensor &sensor) -> void {
  if (this->modbusCtx == nullptr) {
    throw std::runtime_error("Modbus context is not initialized");
  }
  modbus_set_slave(this->modbusCtx, sensor.getAddress());
  // Attempt to read a register to verify connection
  uint16_t reg[1];
  int rc = modbus_read_registers(this->modbusCtx, DEVICE_ADDRESS_ADDRESS,
                                 DEVICE_ADDRESS_ADDRESS_SIZE, reg);

  if (rc == -1) {
    sensor.setStatus(WindSensor::Status::ERROR);
    throw std::runtime_error("Failed to communicate with sensor at address " +
                             std::to_string(sensor.getAddress()));
  } else {
    // Successfully read from device - it's responding at this address
    sensor.setStatus(WindSensor::Status::CONNECTED);
    std::cout << "Successfully connected to sensor at address "
              << sensor.getAddress() << std::endl;
  }
}

auto WindsensorManager::changeSensorAddress(WindSensor &sensor,
                                            unsigned int newAddr) -> void {
  checkSerialConnection(sensor);
  if (sensors.find(newAddr) != sensors.end()) {
    throw std::runtime_error("Sensor with new address already exists");
  }

  modbus_set_slave(this->modbusCtx, sensor.getAddress());

  int rc = modbus_write_register(this->modbusCtx, DEVICE_ADDRESS_ADDRESS,
                                 static_cast<uint16_t>(newAddr));

  if (rc == -1) {
    throw std::runtime_error(
        "Failed to write new address to sensor at address " +
        std::to_string(sensor.getAddress()));
  }

  auto oldAddr = sensor.getAddress();
  // Update internal mapping
  sensors.erase(sensor.getAddress());
  sensor.setAddress(newAddr);
  sensors[newAddr] = sensor;

  std::cout << "Changed sensor address from " << oldAddr << " to " << newAddr
            << std::endl;
}

auto WindsensorManager::checkSerialConnection(const WindSensor &sensor)
    -> void {

  if (this->modbusCtx == nullptr) {
    throw std::runtime_error("Modbus context is not initialized");
  }

  if (sensor.getStatus() != WindSensor::Status::CONNECTED) {
    throw std::runtime_error("Sensor at address " +
                             std::to_string(sensor.getAddress()) +
                             " is not connected");
  }
}

auto WindsensorManager::readWindData(WindSensor &sensor) -> WindMeasurement {
  checkSerialConnection(sensor);

  modbus_set_slave(this->modbusCtx, sensor.getAddress());

  uint16_t reg[WIND_DATA_ADDRESS_SIZE];
  int rc = modbus_read_registers(this->modbusCtx, WIND_DATA_ADDRESS,
                                 WIND_DATA_ADDRESS_SIZE, reg);
  if (rc == -1) {
    sensor.setStatus(WindSensor::Status::ERROR);
    throw std::runtime_error(
        "Failed to read wind data from sensor at address " +
        std::to_string(sensor.getAddress()));
  }
  WindMeasurement measurement;
  measurement.speed = static_cast<float>(reg[0]) / 100.0f;
  measurement.direction = static_cast<float>(reg[1]);
  measurement.unit = SpeedUnit::MPS; // Assuming meters per second

  return measurement;
}

std::vector<unsigned int>
WindsensorManager::scanAddresses(unsigned int startAddr, unsigned int endAddr) {
  if (this->modbusCtx == nullptr) {
    throw std::runtime_error("Modbus context is not initialized");
  }

  std::vector<unsigned int> validAddresses;

  // Validate address range
  if (startAddr < 1)
    startAddr = 1;
  if (endAddr > 247)
    endAddr = 247;
  if (startAddr > endAddr) {
    throw std::invalid_argument(
        "Start address cannot be greater than end address");
  }

  std::cout << "Scanning addresses " << startAddr << " to " << endAddr << "..."
            << std::endl;

  // Scan each address in the range
  for (unsigned int addr = startAddr; addr <= endAddr; ++addr) {
    // Set slave address
    modbus_set_slave(this->modbusCtx, addr);

    // Try to read a register to test if device responds
    uint16_t testReg;
    int rc = modbus_read_registers(this->modbusCtx, DEVICE_ADDRESS_ADDRESS, 1,
                                   &testReg);

    if (rc != -1) {
      // Device responded successfully
      validAddresses.push_back(addr);
      std::cout << "Found device at address: " << addr << std::endl;
    } else {
      // Print progress every 50 addresses
      if (addr % 50 == 0) {
        std::cout << "Scanned up to address " << addr << "..." << std::endl;
      }
    }

    // Small delay between attempts to avoid overwhelming the bus
    usleep(10000); // 10ms delay
  }

  std::cout << "Scan complete. Found " << validAddresses.size() << " devices."
            << std::endl;
  return validAddresses;
}
