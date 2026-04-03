#pragma once
#include <fcntl.h>
#include <linux/input.h>
#include <linux/uinput.h>
#include <string>
#include <sys/file.h>
#include <unistd.h>

#include "daemon.hpp"

class VirtualKeyboard {
public:
  int initKeyboard(const char* device_path);
  void Run();
  void SendKey(int targetKey, int value);
  bool LoadConfig(const std::string &filename);
  void CreateDefaultConfig(const std::string &filename);
  void handleKeyDown(int keyCode);
  void handleKeyUp(int keyCode);
  void Cleanup();
  bool SetupVirtualKeyboard();
  
  GroupState& getGroupInfo(int index) { return m_daemon.getGroupInfo(index); }
  KeyState& getKeyInfo(int index) { return m_daemon.getKeyInfo(index); }

private:
  int m_uinput_fd = -1;
  int m_input_fd = -1;
  std::string m_device_path;
  SnapTapDaemon m_daemon;
};
