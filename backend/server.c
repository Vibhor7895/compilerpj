/*
 * server.c - HTTP Server for C Lexical Analyser
 * Uses libmicrohttpd for HTTP server functionality
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#ifdef _WIN32
#include <windows.h>
#define sleep(x) Sleep((x) * 1000)
#else
#include <unistd.h>
#endif
#include <microhttpd.h>

#include "lexer.h"
#include "cJSON.h"

#define PORT 8080
#define MAX_POST_SIZE (1024 * 1024) /* 1 MB max POST size */

/* Connection info structure for POST data handling */
struct connection_info {
    char *post_data;
    size_t post_size;
};

/* Create JSON response from lexer result */
static char* create_json_response(LexerResult* result) {
    cJSON *root = cJSON_CreateObject();
    cJSON *tokens_array = cJSON_CreateArray();
    cJSON *errors_array = cJSON_CreateArray();
    
    /* Add tokens */
    for (int i = 0; i < result->token_count; i++) {
        Token *t = &result->tokens[i];
        
        /* Skip EOF token in output */
        if (t->type == TOKEN_EOF) continue;
        
        cJSON *token_obj = cJSON_CreateObject();
        cJSON_AddStringToObject(token_obj, "type", token_type_to_string(t->type));
        cJSON_AddStringToObject(token_obj, "lexeme", t->lexeme);
        cJSON_AddNumberToObject(token_obj, "line", t->line);
        cJSON_AddNumberToObject(token_obj, "column", t->column);
        cJSON_AddItemToArray(tokens_array, token_obj);
    }
    
    /* Add errors */
    for (int i = 0; i < result->error_count; i++) {
        LexerError *e = &result->errors[i];
        cJSON *error_obj = cJSON_CreateObject();
        cJSON_AddStringToObject(error_obj, "message", e->message);
        cJSON_AddNumberToObject(error_obj, "line", e->line);
        cJSON_AddNumberToObject(error_obj, "column", e->column);
        cJSON_AddItemToArray(errors_array, error_obj);
    }
    
    cJSON_AddItemToObject(root, "tokens", tokens_array);
    cJSON_AddItemToObject(root, "errors", errors_array);
    
    char *json_string = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    
    return json_string;
}

/* Create error JSON response */
static char* create_error_response(const char* error_message) {
    cJSON *root = cJSON_CreateObject();
    cJSON *tokens_array = cJSON_CreateArray();
    cJSON *errors_array = cJSON_CreateArray();
    
    cJSON *error_obj = cJSON_CreateObject();
    cJSON_AddStringToObject(error_obj, "message", error_message);
    cJSON_AddNumberToObject(error_obj, "line", 0);
    cJSON_AddNumberToObject(error_obj, "column", 0);
    cJSON_AddItemToArray(errors_array, error_obj);
    
    cJSON_AddItemToObject(root, "tokens", tokens_array);
    cJSON_AddItemToObject(root, "errors", errors_array);
    
    char *json_string = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    
    return json_string;
}

/* Send response with CORS headers */
static enum MHD_Result send_response(struct MHD_Connection *connection,
                                     const char *response_data,
                                     unsigned int status_code,
                                     const char *content_type) {
    struct MHD_Response *response;
    enum MHD_Result ret;
    
    response = MHD_create_response_from_buffer(strlen(response_data),
                                               (void*)response_data,
                                               MHD_RESPMEM_MUST_COPY);
    
    /* Add CORS headers */
    MHD_add_response_header(response, "Access-Control-Allow-Origin", "*");
    MHD_add_response_header(response, "Access-Control-Allow-Methods", "GET, POST, OPTIONS");
    MHD_add_response_header(response, "Access-Control-Allow-Headers", "Content-Type");
    MHD_add_response_header(response, "Content-Type", content_type);
    
    ret = MHD_queue_response(connection, status_code, response);
    MHD_destroy_response(response);
    
    return ret;
}

/* Handle OPTIONS preflight request */
static enum MHD_Result handle_options(struct MHD_Connection *connection) {
    return send_response(connection, "", MHD_HTTP_OK, "text/plain");
}

/* Handle POST /api/lex request */
static enum MHD_Result handle_lex_request(struct MHD_Connection *connection,
                                          const char *post_data) {
    char *response_json;
    enum MHD_Result ret;
    
    /* Parse JSON request */
    cJSON *request = cJSON_Parse(post_data);
    if (!request) {
        response_json = create_error_response("Invalid JSON in request body");
        ret = send_response(connection, response_json, MHD_HTTP_BAD_REQUEST, "application/json");
        free(response_json);
        return ret;
    }
    
    /* Get "code" field from request */
    cJSON *code_item = cJSON_GetObjectItem(request, "code");
    if (!code_item || !cJSON_IsString(code_item)) {
        cJSON_Delete(request);
        response_json = create_error_response("Missing or invalid 'code' field in request");
        ret = send_response(connection, response_json, MHD_HTTP_BAD_REQUEST, "application/json");
        free(response_json);
        return ret;
    }
    
    const char *code = code_item->valuestring;
    
    /* Tokenize the code */
    LexerResult result = tokenize_with_errors(code);
    
    /* Create JSON response */
    response_json = create_json_response(&result);
    
    /* Clean up */
    free_lexer_result(&result);
    cJSON_Delete(request);
    
    /* Send response */
    ret = send_response(connection, response_json, MHD_HTTP_OK, "application/json");
    free(response_json);
    
    return ret;
}

/* Request completed callback - clean up connection info */
static void request_completed_callback(void *cls,
                                       struct MHD_Connection *connection,
                                       void **con_cls,
                                       enum MHD_RequestTerminationCode toe) {
    (void)cls;
    (void)connection;
    (void)toe;
    
    struct connection_info *con_info = *con_cls;
    if (con_info) {
        if (con_info->post_data) {
            free(con_info->post_data);
        }
        free(con_info);
        *con_cls = NULL;
    }
}

/* Main request handler */
static enum MHD_Result answer_to_connection(void *cls,
                                           struct MHD_Connection *connection,
                                           const char *url,
                                           const char *method,
                                           const char *version,
                                           const char *upload_data,
                                           size_t *upload_data_size,
                                           void **con_cls) {
    (void)cls;
    (void)version;
    
    /* Handle OPTIONS preflight requests */
    if (strcmp(method, "OPTIONS") == 0) {
        return handle_options(connection);
    }
    
    /* First call for this connection - set up connection info */
    if (*con_cls == NULL) {
        struct connection_info *con_info = malloc(sizeof(struct connection_info));
        if (!con_info) {
            return MHD_NO;
        }
        con_info->post_data = NULL;
        con_info->post_size = 0;
        *con_cls = con_info;
        return MHD_YES;
    }
    
    struct connection_info *con_info = *con_cls;
    
    /* Handle POST data */
    if (strcmp(method, "POST") == 0) {
        if (*upload_data_size > 0) {
            /* Check size limit */
            if (con_info->post_size + *upload_data_size > MAX_POST_SIZE) {
                char *response_json = create_error_response("Request body too large");
                enum MHD_Result ret = send_response(connection, response_json, 
                                                    MHD_HTTP_REQUEST_ENTITY_TOO_LARGE, 
                                                    "application/json");
                free(response_json);
                return ret;
            }
            
            /* Allocate/reallocate buffer for POST data */
            char *new_data = realloc(con_info->post_data, 
                                     con_info->post_size + *upload_data_size + 1);
            if (!new_data) {
                return MHD_NO;
            }
            
            con_info->post_data = new_data;
            memcpy(con_info->post_data + con_info->post_size, 
                   upload_data, *upload_data_size);
            con_info->post_size += *upload_data_size;
            con_info->post_data[con_info->post_size] = '\0';
            
            *upload_data_size = 0;
            return MHD_YES;
        }
        
        /* All POST data received - handle the request */
        if (strcmp(url, "/api/lex") == 0) {
            if (con_info->post_data) {
                return handle_lex_request(connection, con_info->post_data);
            } else {
                char *response_json = create_error_response("Empty request body");
                enum MHD_Result ret = send_response(connection, response_json, 
                                                    MHD_HTTP_BAD_REQUEST, 
                                                    "application/json");
                free(response_json);
                return ret;
            }
        }
    }
    
    /* Handle GET request to root - return simple info */
    if (strcmp(method, "GET") == 0 && strcmp(url, "/") == 0) {
        const char *info = "{\"status\":\"running\",\"name\":\"C Lexical Analyser API\",\"version\":\"1.0.0\",\"endpoints\":[\"/api/lex\"]}";
        return send_response(connection, info, MHD_HTTP_OK, "application/json");
    }
    
    /* Handle GET request to /api/lex - return API info */
    if (strcmp(method, "GET") == 0 && strcmp(url, "/api/lex") == 0) {
        const char *info = "{\"message\":\"Send a POST request with JSON body: {\\\"code\\\": \\\"your C code here\\\"}\"}";
        return send_response(connection, info, MHD_HTTP_OK, "application/json");
    }
    
    /* 404 for unknown endpoints */
    char *response_json = create_error_response("Endpoint not found");
    enum MHD_Result ret = send_response(connection, response_json, 
                                        MHD_HTTP_NOT_FOUND, 
                                        "application/json");
    free(response_json);
    return ret;
}

int main(int argc, char *argv[]) {
    struct MHD_Daemon *daemon;
    int port = PORT;
    
    /* Allow port override via command line */
    if (argc > 1) {
        port = atoi(argv[1]);
        if (port <= 0 || port > 65535) {
            port = PORT;
        }
    }
    
    printf("===========================================\n");
    printf("  C Lexical Analyser HTTP Server\n");
    printf("===========================================\n");
    printf("Starting server on port %d...\n", port);
    
    daemon = MHD_start_daemon(
        MHD_USE_INTERNAL_POLLING_THREAD | MHD_USE_ERROR_LOG,
        port,
        NULL, NULL,                          /* Accept policy callback */
        &answer_to_connection, NULL,         /* Request handler */
        MHD_OPTION_NOTIFY_COMPLETED, &request_completed_callback, NULL,
        MHD_OPTION_END
    );
    
    if (daemon == NULL) {
        fprintf(stderr, "Error: Failed to start HTTP server on port %d\n", port);
        fprintf(stderr, "Make sure the port is not already in use.\n");
        return 1;
    }
    
    printf("Server running at http://localhost:%d\n", port);
    printf("API endpoint: POST http://localhost:%d/api/lex\n", port);
    printf("\nExample usage with curl:\n");
    printf("  curl -X POST http://localhost:%d/api/lex \\\n", port);
    printf("    -H \"Content-Type: application/json\" \\\n");
    printf("    -d '{\"code\": \"int main() { return 0; }\"}'\n");
    printf("\nPress Ctrl+C to stop the server...\n");
    printf("-------------------------------------------\n");
    fflush(stdout);
    
    /* Keep running until interrupted - use sleep loop instead of getchar for better compatibility */
    while (1) {
        sleep(1);
    }
    
    MHD_stop_daemon(daemon);
    printf("\nServer stopped.\n");
    
    return 0;
}
