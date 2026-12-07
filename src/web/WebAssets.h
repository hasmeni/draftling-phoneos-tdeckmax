#pragma once

// Interfaces the API uses from the outside world: the web page in flash (or on
// disk in the simulator) and the host's restart / Wi-Fi-off actions.

#include <cstddef>
#include <cstdint>

class WebAssets {
public:
  virtual ~WebAssets() = default;
  // The embedded index page and its length in bytes.
  virtual const char* indexHtml(size_t& length) = 0;

  // Draftling variant: a public file of the firmware other than the page, by its path ("/pdfjs/pdf.min.js"): the
  // PDF viewer of the file manager's preview. Its bytes as stored (gzip-compressed when `gzip`), never anybody's
  // data. A host without such files (the simulator) has none.
  struct StaticFile {
    const uint8_t* data = nullptr;
    size_t length = 0;
    const char* contentType = "application/octet-stream";
    bool gzip = false;
  };
  virtual bool staticFile(const char* path, StaticFile& out) {
    (void)path;
    (void)out;
    return false;
  }
};

class WebHost {
public:
  virtual ~WebHost() = default;
  virtual void requestRestart() = 0;
  virtual void requestWifiOff() = 0;
};
