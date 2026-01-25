#pragma once
#include "../Server.hpp"
#include <ctime>

bool feed(ClientData& data);
void check_header(const std::string& header, size_t& headers_length, StringMap& headers);
ssize_t validate_headers(size_t headers_start, ClientData& data);
void initialise_upload_request(ClientData& data);
void handle_upload(ClientData& data);
void boundary_search(ClientData& data);
void parse_headers(ClientData& data);
void stream_file(ClientData& data);
