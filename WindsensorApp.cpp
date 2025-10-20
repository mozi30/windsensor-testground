#include "WindsensorManager.hpp"
#include <chrono>
#include <iostream>
#include <modbus.h>
#include <thread>

int main() {
  try {
    WindsensorManager manager("/dev/ttyACM0");
    // manager.scanAddresses();
    auto sensor = manager.addSensor(2);

    auto sensor2 = manager.addSensor(3);

    manager.connect(sensor);
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    manager.connect(sensor2);
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    //  Read wind data
    while (true) {
      auto wakeupTime =
          std::chrono::steady_clock::now() + std::chrono::milliseconds(250);
      auto windData = manager.readWindData(sensor);
      std::cout << "Wind Speed: " << windData.speed << " m/s" << std::endl;
      std::cout << "Wind Direction: " << windData.direction << " degrees"
                << std::endl;
      std::this_thread::sleep_for(std::chrono::milliseconds(300));
      auto windData2 = manager.readWindData(sensor2);
      std::cout << "Wind Speed2: " << windData2.speed << " m/s " << std::endl;
      std::cout << "Wind Direction2: " << windData2.direction << " degrees"
                << std::endl;
      std::this_thread::sleep_for(std::chrono::milliseconds(300));
      std::this_thread::sleep_until(wakeupTime);
    }
  } catch (const std::exception &e) {
    std::cerr << "Error: " << e.what() << std::endl;
    return 1;
  }

  return 0;
}
