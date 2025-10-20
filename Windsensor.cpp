
#include "Windsensor.hpp"
WindSensor::WindSensor(unsigned int addr) : address(addr) {
  status = Status::NOT_CONNECTED;
}
