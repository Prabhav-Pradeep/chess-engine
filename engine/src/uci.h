#pragma once
#include <string>

// Universal Chess Interface: the text protocol between engines and GUIs.
// Spec: https://backscattering.de/chess/uci/
void uci_loop();

// Thread-safe write of one line to stdout (the search thread prints too).
void uci_send(const std::string& line);
