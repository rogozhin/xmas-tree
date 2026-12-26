#ifndef NYT_OTA_UDP_h
#define NYT_OTA_UDP_h

#define OTA_REQUEST_LENGTH 37 // "_arduino._tcp.local", the only request ArduinoOTA answers

// Every phone and computer around sends discovery (mDNS) packets, often several in a row. ArduinoOTA
// reads them all from the wifi module just to skip them, and the leds freeze: it is up to 0.1 s for
// a packet. So drop them inside the module
template <class NetUDP>
class OtaUDP : public NetUDP {
public:
  int parsePacket() override {
    int length = NetUDP::parsePacket();
    if (length <= 0 || length == OTA_REQUEST_LENGTH) {
      return length;
    }
    NetUDP::flush();
    // Some versions of the module can ignore flush, and then new packets do not come until this one is read
    if (NetUDP::available() > 0) {
      NetUDP::read();
    }
    return 0;
  }
};

#endif
