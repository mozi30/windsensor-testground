#pragma once

enum class SpeedUnit { MPS, KPH, MPH, KNots };

struct WindMeasurement {
  float speed;     // Wind speed
  float direction; // Wind direction in degrees

  SpeedUnit unit; // Unit of measurement
};

class WindSensor {
public:
  enum class Status { NOT_CONNECTED, CONNECTED, ERROR };
  WindSensor(unsigned int addr = 1);

  unsigned int getAddress() const { return address; }

  void setAddress(unsigned int addr) { address = addr; }

  Status getStatus() const { return status; }

  void setStatus(Status stat) { status = stat; }

private:
  unsigned int address;
  Status status;
};
