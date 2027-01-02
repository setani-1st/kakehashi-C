#include "model/api.h"

#include <cjson/cJSON.h>
#include <curl/curl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define API_URL "https://api.deepseek.com/chat/completions"
#define API_MODEL "deepseek-flash"

typedef struct { char *data; size_t len; } buffer;

static size_t collect(char *chunk, size_t size, size_t n, void *userdata)
{
    buffer *b = userdata;
    size_t bytes = size * n;
    char *grown = realloc(b->data, b->len + bytes + 1);
    if (grown == NULL) return 0;   /* makes curl stop with an error */

    b->data = grown;
    memcpy(b->data + b->len, chunk, bytes);
    b->len += bytes;
    b->data[b->len] = '\0';
    return bytes;
}

static void add_message(cJSON *messages, const char *role, const char *text)
{
    cJSON *m = cJSON_CreateObject();
    cJSON_AddStringToObject(m, "role", role);
    cJSON_AddStringToObject(m, "content", text);
    cJSON_AddItemToArray(messages, m);
}

static char *build_body(const char *system, const char *user, int json_mode)
{
    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "model", API_MODEL);
    cJSON *messages = cJSON_AddArrayToObject(root, "messages");
    add_message(messages, "system", system);
    add_message(messages, "user", user);
    cJSON *thinking = cJSON_AddObjectToObject(root, "thinking");
    cJSON_AddStringToObject(thinking, "type", "disabled");

    if (json_mode) {
        cJSON *format = cJSON_AddObjectToObject(root, "response_format");
        cJSON_AddStringToObject(format, "type", "json_object");
    }
    char *body = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    return body;
}

/* Takes choices[0].message.content, rejecting cut-off replies. */
static kh_error parse_reply(const char *json, char **reply)
{
    cJSON *root = cJSON_Parse(json);
    cJSON *choice = cJSON_GetArrayItem(
        cJSON_GetObjectItem(root, "choices"), 0);
    cJSON *finish = cJSON_GetObjectItem(choice, "finish_reason");
    cJSON *content = cJSON_GetObjectItem(
        cJSON_GetObjectItem(choice, "message"), "content");

    kh_error err = KH_ERR_API;
    if (cJSON_IsString(finish) && strcmp(finish->valuestring, "stop") == 0 &&
        cJSON_IsString(content) && content->valuestring[0] != '\0') {
        *reply = strdup(content->valuestring);
        err = *reply ? KH_OK : KH_ERR_MEMORY;
    }
    cJSON_Delete(root);
    return err;
}

kh_error kh_api_chat(const char *system, const char *user, int json_mode, char **reply)
{
    if (system == NULL || user == NULL || reply == NULL) {
        return KH_ERR_ARGUMENT;
    }
    *reply = NULL;

    const char *key = getenv("DEEPSEEK_API_KEY");
    if (key == NULL || key[0] == '\0') {
        fprintf(stderr, "DEEPSEEK_API_KEY is not set\n");
        return KH_ERR_API;
    }
    char auth[512];
    int n = snprintf(auth, sizeof auth, "Authorization: Bearer %s", key);
    if (n < 0 || (size_t)n >= sizeof auth) return KH_ERR_ARGUMENT;

    char *body = build_body(system, user, json_mode);
    CURL *curl = curl_easy_init();
    struct curl_slist *headers = NULL;
    headers = curl_slist_append(headers, "Content-Type: application/json");
    headers = curl_slist_append(headers, auth);
    buffer response = {0};
    kh_error err = KH_ERR_API;

    if (body != NULL && curl != NULL && headers != NULL) {
        curl_easy_setopt(curl, CURLOPT_URL, API_URL);
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body);
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, collect);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
        curl_easy_setopt(curl, CURLOPT_TIMEOUT, 120L);

        CURLcode code = curl_easy_perform(curl);
        long status = 0;
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);

        if (code != CURLE_OK) {
            fprintf(stderr, "network: %s\n", curl_easy_strerror(code));
        } else if (status != 200) {
            fprintf(stderr, "HTTP %ld: %s\n", status,
                    response.data ? response.data : "");
        } else if (response.data != NULL) {
            err = parse_reply(response.data, reply);
        }
    }

    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);
    cJSON_free(body);
    free(response.data);
    return err;
}