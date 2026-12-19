#include "system/desktop_entry.h"
#include "system/desktop_entry_launch.h"
#include "tests/test_check.h"

#include <cerrno>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <sys/stat.h>
#include <thread>
#include <unistd.h>
#include <vector>

namespace {

  void checkArgs(
      const std::optional<desktop_entry_launch::PreparedCommand>& command, const std::vector<std::string>& expected
  ) {
    TEST_CHECK(command.has_value());
    TEST_CHECK(command->args == expected);
  }

  std::string makeExecutableFixture() {
    char path[] = "/tmp/noctalia-terminal-fixture-XXXXXX";
    const int fd = mkstemp(path);
    if (fd >= 0) {
      close(fd);
      chmod(path, 0700);
    }
    return path;
  }

  std::string makeExecutableFixtureNamed(const char* name) {
    char dir[] = "/tmp/noctalia-terminal-fixture-dir-XXXXXX";
    if (mkdtemp(dir) == nullptr) {
      return {};
    }

    std::string path(dir);
    path.push_back('/');
    path.append(name);

    FILE* file = std::fopen(path.c_str(), "w");
    if (file != nullptr) {
      std::fclose(file);
      chmod(path.c_str(), 0700);
    }
    return path;
  }

  std::string dirnameOf(const std::string& path) {
    const auto slash = path.rfind('/');
    return slash == std::string::npos ? std::string{} : path.substr(0, slash);
  }

  void checkLaunchPrefix() {
    using namespace std::chrono_literals;
    const std::string wrapper = makeExecutableFixtureNamed("wrapper");
    TEST_CHECK(!wrapper.empty());
    const std::string directory = dirnameOf(wrapper);
    {
      std::ofstream script(wrapper);
      script << R"(#!/bin/sh
[ -n "$LAUNCH_FIXTURE_STATUS_FD" ] && [ "$#" = 3 ] && [ "$1" = "--" ] && [ "$2" = "/usr/bin/true" ] && [ "$3" = "one argument" ] &&
[ "$XDG_ACTIVATION_TOKEN" = "launch-fixture" ] && [ "$DESKTOP_STARTUP_ID" = "launch-fixture" ] &&
exec /usr/bin/touch passed
)";
      TEST_CHECK(script.good());
    }
    DesktopEntry entry;
    entry.exec = R"(/usr/bin/true "one argument")";
    entry.workingDir = directory;
    desktop_entry_launch::LaunchOptions options;
    options.execPrefix = {{wrapper, "--"}, "LAUNCH_FIXTURE_STATUS_FD"};
    options.activationToken = "launch-fixture";
    TEST_CHECK(desktop_entry_launch::launchEntry(entry, options));

    const std::string marker = directory + "/passed";
    const auto deadline = std::chrono::steady_clock::now() + 2s;
    while (access(marker.c_str(), F_OK) != 0 && std::chrono::steady_clock::now() < deadline) {
      std::this_thread::sleep_for(10ms);
    }
    const bool passed = std::remove(marker.c_str()) == 0;
    std::remove(wrapper.c_str());
    rmdir(directory.c_str());
    TEST_CHECK(passed);

    entry.workingDir.clear();
    options.execPrefix = {{"/proc/self/exe", "--fixture-exec-failure"}, "LAUNCH_FIXTURE_STATUS_FD"};
    TEST_CHECK(!desktop_entry_launch::launchEntry(entry, options));
  }

} // namespace

int main(int argc, char** argv) {
  if (argc > 1 && std::string_view(argv[1]) == "--fixture-exec-failure") {
    if (const char* fd = std::getenv("LAUNCH_FIXTURE_STATUS_FD")) {
      const int error = ENOENT;
      TEST_CHECK(write(std::atoi(fd), &error, sizeof(error)) == sizeof(error));
    }
    return 127;
  }
  checkArgs(desktop_entry_launch::prepareCommand("Telegram -- %U", false), {"Telegram", "--"});

  checkArgs(
      desktop_entry_launch::prepareCommand("sample --name %% --file %f --url %U --keep", false),
      {"sample", "--name", "%", "--file", "--url", "--keep"}
  );

  checkArgs(
      desktop_entry_launch::prepareCommand("sample --title \"Hello World\" --single 'Two Words'", false),
      {"sample", "--title", "Hello World", "--single", "Two Words"}
  );

  checkArgs(
      desktop_entry_launch::prepareCommand(R"(/bin/sh -c "\\$SHELL -i -c scrcpy")", false),
      {"/bin/sh", "-c", "$SHELL -i -c scrcpy"}
  );

  checkArgs(
      desktop_entry_launch::prepareCommand("SAL_USE_VCLPLUGIN=gtk3 libreoffice --writer %U", false),
      {"env", "SAL_USE_VCLPLUGIN=gtk3", "libreoffice", "--writer"}
  );

  checkArgs(
      desktop_entry_launch::prepareCommand("FOO=\"a b\" _BAR1=2 sample --opt=value", false),
      {"env", "FOO=a b", "_BAR1=2", "sample", "--opt=value"}
  );

  TEST_CHECK(!desktop_entry_launch::prepareCommand("FOO=bar", false).has_value());

  desktop_entry_launch::PrepareOptions terminalOptions;
  const std::string fakeTerminal = makeExecutableFixture();
  terminalOptions.terminalCandidates = {"missing-terminal-candidate", fakeTerminal};
  const auto fakeTerminalCommand = desktop_entry_launch::prepareCommand("sample --flag", true, terminalOptions);
  std::remove(fakeTerminal.c_str());
  checkArgs(fakeTerminalCommand, {fakeTerminal, "-e", "sh", "-lc", "sample --flag"});

  // Terminal candidates keep literal backslashes inside double quotes.
  const std::string backslashTerminal = makeExecutableFixture();
  terminalOptions.terminalCandidates = {backslashTerminal + R"( --title "a\\b")"};
  const auto backslashCommand = desktop_entry_launch::prepareCommand("sample", true, terminalOptions);
  std::remove(backslashTerminal.c_str());
  checkArgs(backslashCommand, {backslashTerminal, "--title", R"(a\\b)", "-e", "sh", "-lc", "sample"});

  const char* oldPathRaw = std::getenv("PATH");
  const bool hadOldPath = oldPathRaw != nullptr;
  const std::string oldPath = hadOldPath ? oldPathRaw : std::string{};
  const std::string fakeGnomeTerminal = makeExecutableFixtureNamed("gnome-terminal");
  const std::string fakeTerminalDir = dirnameOf(fakeGnomeTerminal);
  if (!fakeTerminalDir.empty()) {
    setenv("PATH", (fakeTerminalDir + ":" + oldPath).c_str(), 1);
  }
  terminalOptions.terminalCandidates = {"gnome-terminal"};
  const auto gnomeTerminalCommand = desktop_entry_launch::prepareCommand("sample --flag", true, terminalOptions);
  if (hadOldPath) {
    setenv("PATH", oldPath.c_str(), 1);
  } else {
    unsetenv("PATH");
  }
  std::remove(fakeGnomeTerminal.c_str());
  rmdir(fakeTerminalDir.c_str());
  checkArgs(gnomeTerminalCommand, {"gnome-terminal", "--", "sh", "-lc", "sample --flag"});

  desktop_entry_launch::PrepareOptions noTerminalDiscovery;
  noTerminalDiscovery.useSystemTerminalDiscovery = false;
  TEST_CHECK(!desktop_entry_launch::prepareCommand("sample --flag", true, noTerminalDiscovery).has_value());

  TEST_CHECK(!desktop_entry_launch::prepareCommand(" %f %U ", false).has_value());

  const std::vector<std::string> terminalArgs{"ghostty", "-e", "sh", "-lc", R"(echo "a b" 'c')"};
  checkArgs(
      desktop_entry_launch::wrapCommand("niri msg action spawn -- $CMD", terminalArgs),
      {"niri", "msg", "action", "spawn", "--", "ghostty", "-e", "sh", "-lc", R"(echo "a b" 'c')"}
  );
  // Quoted placeholders hand the shell a string that re-parses to the same argv.
  checkArgs(
      desktop_entry_launch::wrapCommand(R"(sh -c "exec $CMD")", terminalArgs),
      {"sh", "-c", R"(exec 'ghostty' '-e' 'sh' '-lc' 'echo "a b" '\''c'\''')"}
  );
  checkArgs(
      desktop_entry_launch::wrapCommand("sh -c 'exec $CMD'", terminalArgs),
      {"sh", "-c", R"(exec 'ghostty' '-e' 'sh' '-lc' 'echo "a b" '\''c'\''')"}
  );

  checkLaunchPrefix();
  return 0;
}
