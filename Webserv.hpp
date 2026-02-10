#ifndef WEBSERV_HPP
#define WEBSERV_HPP

#include <dirent.h>
#include "parser/Parser.hpp"
#include "Server/Parsing/Parser.hpp"
#include "Server/Server.hpp"

#define TOKEN_EXP_MIN 1

typedef std::string str;

str itostring(long long number);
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

#define RESPONSE_BUFFER_SIZE 65000

str get_random_tokken();
class File
{
	public:
        File()
		{
			bytes_sent = 0;
			bytes_to_send = 0;
			is_dir = false;
			is_read = false;
			is_write = false;
			is = false;
			is_error = false;
			is_exec = false;
			is_cgi = false;
			is_autoindex = false;
			is_exec = false;
			is_reg = false;
			d = NULL;
			is_del = false;
		}
        File(const File &obj)
        {
            this->file = obj.file;
			this->filename = obj.filename;
			this->path = obj.path;
			this->is = obj.is;
			this->size = obj.size;
			this->is_read = obj.is_read;
			this->is_write = obj.is_write;
			this->is_dir = obj.is_dir;
			this->bytes_sent = obj.bytes_sent;
			this->bytes_to_send = obj.bytes_to_send;
			this->is_exec = obj.is_exec;
			this->is_cgi = obj.is_cgi;
			this->is_autoindex = obj.is_autoindex;
			this->is_exec = obj.is_exec;
			this->is_reg = obj.is_reg;
			this->d = obj.d;
			this->is_del = obj.is_del;
			this->is_error = obj.is_error;
			for (int i = 0; i < RESPONSE_BUFFER_SIZE; i++)
			{
				this->buff[i] = obj.buff[i];
			}
        }
        File &operator=(const File &obj)
        {
			this->file = obj.file;
			this->filename = obj.filename;
			this->path = obj.path;
			this->is = obj.is;
			this->size = obj.size;
			this->is_read = obj.is_read;
			this->is_write = obj.is_write;
			this->is_dir = obj.is_dir;
			this->bytes_sent = obj.bytes_sent;
			this->bytes_to_send = obj.bytes_to_send;
			this->is_exec = obj.is_exec;
			this->is_cgi = obj.is_cgi;
			this->is_autoindex = obj.is_autoindex;
			this->is_exec = obj.is_exec;
			this->is_reg = obj.is_reg;
			this->d = obj.d;
			this->is_del = obj.is_del;
			this->is_error = obj.is_error;
			for (int i = 0; i < RESPONSE_BUFFER_SIZE; i++)
			{
				this->buff[i] = obj.buff[i];
			}
			return *this;
		}
		char	buff[RESPONSE_BUFFER_SIZE];
		str		filename;
		str		path;
		std::ifstream *file;
		size_t	size;
		ssize_t	bytes_sent;
		ssize_t	bytes_to_send;
		DIR		*d;
		bool	is_dir;
		bool	is_read;
		bool	is_write;
		bool	is;
		bool	is_error;
		bool	is_cgi;
		bool	is_autoindex;
		bool	is_exec;
		bool	is_reg;
		bool	is_del;
		void	file_stat();
};

str get_random_tokken();

struct Token
{
	time_t timestamp;
	str tk;
	Token(str &vl):tk(vl) 
	{
		std::time(&timestamp);
	}
	Token()
	{
		tk = get_random_tokken();
		std::time(&timestamp);
	}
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
		std::vector <Token> tokkens;
		std::map <str,str> users;
        void add_new_connection(int fd);
        void client_read(int fd, ClientData& client_data);
        void send_error_code(int fd, int error_code);
        void safe_close(int fd);
		void keep_alive(int fd);
        void read_events(int fd);
		void free_files();
		void pending_response(int fd);
		bool login_required(int fd, File &file);
		bool login(int fd, File &file);
		bool token_validity(str tokken);
		Token	new_tokken();
		str get_cookie_value(int fd, str cookie);
		void set_cookie(int fd, str &key, str &val);
        void write_events(int fd);
		void start_sending_file(int fd, File &file, int status);
        Location *check_location(int serverfd , std::string& client_path);
		void disconnect_events(int fd);
        void cgi(int fd);
        void cgi_response(int fd);
		void sending_cgi_response(int fd);
        bool feed(ClientData& data);
        void valid_request_line(const std::string& buffer, size_t& headers_start, ClientData& data);
        void valid_method(ClientData& data);
        void initialise_post_request(ClientData& client_data);
		void initialise_upload_request(ClientData& data);
		void print_client_addr(ClientData& data);
		void  initialise_session_body(ClientData& data);
		void timeout_inactive_clients();
		void send_error_page(int fd, int code);
};
str get_file_form_uri(str &location, str &uri, str &root);
char to_lower(char c);
#endif