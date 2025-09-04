#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdarg.h>
#include <time.h>

#define PORT 8080
#define BUFFER_SIZE 1024
#define PUBLIC_DIR "./public"

void send_response(int client_sock, const char *status, const char *content_type, const char *body) {
    char response[BUFFER_SIZE * 2];
    snprintf(response, sizeof(response),
        "HTTP/1.1 %s\r\n"
        "Content-Type: %s\r\n"
        "X-Content-Type-Options: nosniff\r\n"
        "X-Frame-Options: DENY\r\n"
        "X-XSS-Protection: 1; mode=block\r\n"
        "Content-Length: %zu\r\n"
        "Connection: close\r\n"
        "\r\n"
        "%s",
        status, content_type, strlen(body), body);
    send(client_sock, response, strlen(response), 0);
}

void send_file(int client_sock, const char *filename, const char *content_type) {
    char full_path[256];
    snprintf(full_path, sizeof(full_path), "%s/%s", PUBLIC_DIR, filename);
    
    FILE *file = fopen(full_path, "r");
    if (!file) {
        send_response(client_sock, "404 Not Found", "text/html", 
                     "<h1>404 - File Not Found</h1>");
        return;
    }
    
    // Get file size
    fseek(file, 0, SEEK_END);
    long file_size = ftell(file);
    fseek(file, 0, SEEK_SET);
    
    // Read file content
    char *file_content = malloc(file_size + 1);
    fread(file_content, 1, file_size, file);
    file_content[file_size] = '\0';
    fclose(file);
    
    // Send HTTP headers
    char headers[BUFFER_SIZE];
    snprintf(headers, sizeof(headers),
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %ld\r\n"
        "Connection: close\r\n"
        "\r\n",
        content_type, file_size);
    send(client_sock, headers, strlen(headers), 0);
    
    // Send file content
    send(client_sock, file_content, file_size, 0);
    free(file_content);
}

void execute_php(int client_sock, const char *filename) {
    char full_path[256];
    snprintf(full_path, sizeof(full_path), "%s/%s", PUBLIC_DIR, filename);
    
    // Check if file exists
    if (access(full_path, F_OK) == -1) {
        send_response(client_sock, "404 Not Found", "text/html", 
                     "<h1>404 - PHP File Not Found</h1>");
        return;
    }
    
    // Execute PHP script using popen (simple approach)
    char command[512];
    snprintf(command, sizeof(command), "php %s", full_path);
    
    FILE *php_output = popen(command, "r");
    if (!php_output) {
        send_response(client_sock, "500 Internal Server Error", "text/html", 
                     "<h1>500 - PHP Execution Failed</h1>");
        return;
    }
    
    // Read PHP output and send to client
    char buffer[BUFFER_SIZE];
    size_t bytes_read;
    
    // Send HTTP headers first
    send(client_sock, "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\n\r\n", 44, 0);
    
    while ((bytes_read = fread(buffer, 1, sizeof(buffer), php_output)) > 0) {
        send(client_sock, buffer, bytes_read, 0);
    }
    
    pclose(php_output);
}

const char *get_content_type(const char *filename) {
    const char *ext = strrchr(filename, '.');
    if (!ext) return "text/plain";
    
    if (strcmp(ext, ".html") == 0) return "text/html";
    if (strcmp(ext, ".css") == 0) return "text/css";
    if (strcmp(ext, ".js") == 0) return "application/javascript";
    if (strcmp(ext, ".png") == 0) return "image/png";
    if (strcmp(ext, ".jpg") == 0 || strcmp(ext, ".jpeg") == 0) return "image/jpeg";
    if (strcmp(ext, ".php") == 0) return "text/html"; // PHP outputs HTML
    
    return "text/plain";
}

void log_message(const char *format, ...) {
    FILE *log_file = fopen("server.log", "a");
    if (log_file) {
        time_t now = time(NULL);
        struct tm *tm_info = localtime(&now);
        char timestamp[20];
        strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", tm_info);
        
        fprintf(log_file, "[%s] ", timestamp);
        
        va_list args;
        va_start(args, format);
        vfprintf(log_file, format, args);
        va_end(args);
        
        fprintf(log_file, "\n");
        fclose(log_file);
    }
    
    // Also print to console
    va_list args;
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    printf("\n");
}

void handle_request(int client_sock, const char *request) {
   // Check for suspicious patterns (like your /g4m1/ blocking)
    if (strstr(request, "/g4m1/") != NULL || strstr(request, "wp-admin") != NULL) {
        log_message("Blocked suspicious request: %s", request);
        send_response(client_sock, "403 Forbidden", "text/html", 
                     "<h1>403 Forbidden</h1><p>Request blocked by security rules</p>");
        return;
    }
    // Parse the request to get the requested path
    char method[16], path[256];
    sscanf(request, "%s %s", method, path);
    
    printf("Request: %s %s\n", method, path);
    
    // Determine the filename to serve
    const char *filename;
    if (strcmp(path, "/") == 0) {
        filename = "index.html";
    } else {
        // Skip leading slash if present
        filename = (path[0] == '/') ? path + 1 : path;
        if (strlen(filename) == 0) {
            filename = "index.html";
        }
    }
    
    log_message("Serving file: %s\n", filename);
    
    // Remove leading slash
    if (strlen(filename) == 0) {
        filename = "index.html";
    }
    
    // Check if it's a PHP file
    if (strstr(filename, ".php") != NULL) {
        log_message("Executing PHP: %s\n", filename);
        execute_php(client_sock, filename);
    } else {
        log_message("Serving file: %s\n", filename);
        const char *content_type = get_content_type(filename);
        send_file(client_sock, filename, content_type);
    }
}

int main() {
    int server_fd, client_sock;
    struct sockaddr_in address;
    int addrlen = sizeof(address);
    char buffer[BUFFER_SIZE] = {0};
    
    // Create socket
    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
        perror("Socket failed");
        exit(EXIT_FAILURE);
    }
    
    // Set socket options
    int opt = 1;
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt))) {
        perror("setsockopt");
        exit(EXIT_FAILURE);
    }
    
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);
    
    // Bind socket
    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("Bind failed");
        exit(EXIT_FAILURE);
    }
    
    // Listen
    if (listen(server_fd, 10) < 0) {
        perror("Listen");
        exit(EXIT_FAILURE);
    }
    
    printf("C PHP Server running on http://localhost:%d\n", PORT);
    printf("Serving files from: %s\n", PUBLIC_DIR);
    printf("Press Ctrl+C to stop the server\n");
    
    while (1) {
        // Accept connection
        if ((client_sock = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen)) < 0) {
            perror("Accept");
            continue;
        }
        
        // Read request
        int bytes_read = read(client_sock, buffer, BUFFER_SIZE - 1);
        if (bytes_read > 0) {
            buffer[bytes_read] = '\0';
            handle_request(client_sock, buffer);
        }
        
        close(client_sock);
    }
    
    close(server_fd);
    return 0;
}
