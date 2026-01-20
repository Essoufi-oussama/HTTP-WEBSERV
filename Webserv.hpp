#ifndef WEBSERV_HPP
#define WEBSERV_HPP

#include <dirent.h>
#include "parser/Parser.hpp"
#include "Server/Parsing/Parser.hpp"
#include "Server/Server.hpp"

typedef std::string str;

str itostring(int number);
std::string err_page(size_t err_code, std::string message);
std::string http_status_text(int code);

class Webserv
{
    private:
        Parser data;
    public:
        Webserv(int ac, char **av);
        // ~Webserv();
        // Webserv(const Webserv &obj);
        // Webserv &operator=(const Webserv &obj);
};

#define RESPONSE_BUFFER_SIZE 1024

class File
{
	public:
        File()
		{
			bytes_sent = 0;
			bytes_to_send = 0;
			is_dir = false;
			is_read = false;
			is = false;
			is_error = false;
			is_exec = false;
		}
        File(const File &obj)
        {
            this->file = obj.file;
			this->filename = obj.filename;
			this->is = obj.is;
			this->size = obj.size;
			this->is_dir = obj.is_read;
			this->is_dir = obj.is_dir;
			this->bytes_sent = obj.bytes_sent;
			this->bytes_to_send = obj.bytes_to_send;
			this->is_exec = obj.is_exec;
			for (int i = 0; i < RESPONSE_BUFFER_SIZE; i++)
			{
				this->buff[i] = obj.buff[i];
			}
        }
        File &operator=(const File &obj)
        {
			this->file = obj.file;
			this->filename = obj.filename;
			this->is = obj.is;
			this->size = obj.size;
			this->is_dir = obj.is_read;
			this->is_dir = obj.is_dir;
			this->bytes_sent = obj.bytes_sent;
			this->bytes_to_send = obj.bytes_to_send;
			this->is_exec = obj.is_exec;
			for (int i = 0; i < RESPONSE_BUFFER_SIZE; i++)
			{
				this->buff[i] = obj.buff[i];
			}
			return *this;
		}
		char	buff[RESPONSE_BUFFER_SIZE];
		str		filename;
		std::ifstream *file;
		size_t	size;
		ssize_t	bytes_sent;
		ssize_t	bytes_to_send;
		bool	is_dir;
		bool	is_read;
		bool	is;
		bool	is_error;
		bool	is_exec;
		void	file_stat();
};

typedef std::map<int, File> ResponseMap;

class Server
{
    public:
        Server();
        Server(std::vector<Server_data>& server_configs);
        ~Server();
        void run(); 
    private:
        int epoll_fd;
        ClientDataMap client_map;
        ServerMap server_map;
		ResponseMap pending_responses;
        void add_new_connection(int fd);
        void client_read(int fd, ClientData& client_data);
        void send_error_code(int fd, int error_code);
        void safe_close(int fd, ClientDataMap& map);
        void read_events(int fd);
        void write_events(int fd);
        Location *check_location(int serverfd , std::string& client_path);
		void disconnect_events(int fd);
        int cgi(int fd);

        bool feed(ClientData& data);
        void valid_request_line(const std::string& buffer, size_t& headers_start, ClientData& data);
        void valid_method(ClientData& data);
        void initialise_post_request(ClientData& client_data);
};

#endif