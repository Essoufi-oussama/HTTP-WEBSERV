#pragma once
#include "Server.hpp"


bool check_body(Data& client_data);
bool feed(Data& data);
void check_header(const std::string& header, size_t& headers_length, Data& data);
int validate_headers(size_t headers_start, const std::string& method, Data& data);

