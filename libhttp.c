#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/types.h>
#include <dirent.h>

#include "libhttp.h"
#include "libfile.h"

#define LIBHTTP_REQUEST_MAX_SIZE 8192

void http_fatal_error(char* message) {
  fprintf(stderr, "%s\n", message);
  exit(ENOBUFS);
}

struct http_request* http_request_parse(int fd) {
  struct http_request* request = malloc(sizeof(struct http_request));
  if (!request)
    http_fatal_error("Malloc failed");

  char* read_buffer = malloc(LIBHTTP_REQUEST_MAX_SIZE + 1);
  if (!read_buffer)
    http_fatal_error("Malloc failed");

  int bytes_read = read(fd, read_buffer, LIBHTTP_REQUEST_MAX_SIZE);
  read_buffer[bytes_read] = '\0'; /* Always null-terminate. */

  char *read_start, *read_end;
  size_t read_size;

  do {
    /* Read in the HTTP method: "[A-Z]*" */
    read_start = read_end = read_buffer;
    while (*read_end >= 'A' && *read_end <= 'Z')
      read_end++;
    read_size = read_end - read_start;
    if (read_size == 0)
      break;
    request->method = malloc(read_size + 1);
    memcpy(request->method, read_start, read_size);
    request->method[read_size] = '\0';

    /* Read in a space character. */
    read_start = read_end;
    if (*read_end != ' ')
      break;
    read_end++;

    /* Read in the path: "[^ \n]*" */
    read_start = read_end;
    while (*read_end != '\0' && *read_end != ' ' && *read_end != '\n')
      read_end++;
    read_size = read_end - read_start;
    if (read_size == 0)
      break;
    request->path = malloc(read_size + 1);
    memcpy(request->path, read_start, read_size);
    request->path[read_size] = '\0';

    /* Read in HTTP version and rest of request line: ".*" */
    read_start = read_end;
    while (*read_end != '\0' && *read_end != '\n')
      read_end++;
    if (*read_end != '\n')
      break;
    read_end++;

    free(read_buffer);
    return request;
  } while (0);

  /* An error occurred. */
  free(request);
  free(read_buffer);
  return NULL;
}

char* http_get_response_message(int status_code) {
  switch (status_code) {
    case 100:
      return "Continue";
    case 200:
      return "OK";
    case 301:
      return "Moved Permanently";
    case 302:
      return "Found";
    case 304:
      return "Not Modified";
    case 400:
      return "Bad Request";
    case 401:
      return "Unauthorized";
    case 403:
      return "Forbidden";
    case 404:
      return "Not Found";
    case 405:
      return "Method Not Allowed";
    default:
      return "Internal Server Error";  // 500
  }
}

void http_start_response(int fd, int status_code) {
  dprintf(fd, "HTTP/1.0 %d %s\r\n", status_code, http_get_response_message(status_code));
}

void http_send_header(int fd, char* key, char* value) { dprintf(fd, "%s: %s\r\n", key, value); }

void http_end_headers(int fd) { dprintf(fd, "\r\n"); }

char* http_get_mime_type(char* file_name) {
  char* file_extension = strrchr(file_name, '.');
  if (file_extension == NULL) {
    return "text/plain";
  }

  if (strcmp(file_extension, ".html") == 0 || strcmp(file_extension, ".htm") == 0) {
    return "text/html";
  } else if (strcmp(file_extension, ".jpg") == 0 || strcmp(file_extension, ".jpeg") == 0) {
    return "image/jpeg";
  } else if (strcmp(file_extension, ".png") == 0) {
    return "image/png";
  } else if (strcmp(file_extension, ".css") == 0) {
    return "text/css";
  } else if (strcmp(file_extension, ".js") == 0) {
    return "application/javascript";
  } else if (strcmp(file_extension, ".pdf") == 0) {
    return "application/pdf";
  } else {
    return "text/plain";
  }
}

/*
 * Puts `<a href="/path/filename">filename</a><br/>` into the provided buffer.
 * The resulting string in the buffer is null-terminated. It is the caller's
 * responsibility to ensure that the buffer has enough space for the resulting string.
 */
void http_format_href(char* buffer, const char* path, const char* filename) {
  int length = strlen("<a href=\"//\"></a><br/>") + strlen(path) + strlen(filename) * 2 + 1;
  snprintf(buffer, length, "<a href=\"/%s/%s\">%s</a><br/>", path, filename, filename);
}

/*
 * Puts `path/index.html` into the provided buffer.
 * The resulting string in the buffer is null-terminated.
 * It is the caller's responsibility to ensure that the
 * buffer has enough space for the resulting string.
 */
void http_format_index(char* buffer, char* path) {
  int length = strlen(path) + strlen("/index.html") + 1;
  snprintf(buffer, length, "%s/index.html", path);
}

/**
 * Send the content corresponding to the file path to the socket.
 * @returns true if send succesfully, false otherwise.
 */
bool http_send_file(int client_sock_fd, const char* path) {
  int file_fd = open(path, O_RDONLY);
  if (file_fd < 0) return false;

  transfer_stream(file_fd, client_sock_fd);

  close(file_fd);

  return true;
}

/**
 * Send a line to the client.
 */
void http_send_line(int fd, const char* line) {
  if (fd < 0 || line == NULL) return;
  dprintf(fd, "%s\r\n", line);
}

/**
 * Send the directory of the 
 */
bool http_send_dir(int client_sock_fd, const char* path) {
  DIR* dir = opendir(path);
  if (dir == NULL) return false;

  char ref_buf[1024];

  struct dirent* entry;
  while ((entry = readdir(dir)) != NULL){
    http_format_href(ref_buf, path, entry->d_name);
    http_send_line(client_sock_fd, ref_buf);
  }
  
  closedir(dir);

  return true;
}

/**
 * Response bad http header to the client.
 */
void http_bad_response(int fd, int status_code) {
  http_start_response(fd, status_code);
  http_send_header(fd, "Content-Type", "text/html");
  http_end_headers(fd);
}