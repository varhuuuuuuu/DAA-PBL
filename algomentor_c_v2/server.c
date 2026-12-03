#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <unistd.h>
#include <libgen.h>
#include <pthread.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include "daa_data.h"

#define DEFAULT_PORT 5008
#define MAX_REQ_SIZE 65536
#define AI_MENTOR_NAME "Prof. Aarav"
#define AI_MENTOR_ROLE "DAA Study Mentor"
#define YOUTUBE_STUDY_URL "https://youtube.com/@learnwithdrskumain"
#define DEFAULT_GEMINI_KEY "AQ.Ab8RN6LtsYQ1GK_TPpRzcUElf20t_5B7x3P21kVGLgxLegDLqw"

static char EXE_DIR[1024] = ".";

static void json_escape(const char *src, char *dst, size_t dst_sz) {
    size_t j = 0;
    for (size_t i = 0; src[i] != '\0' && j + 6 < dst_sz; i++) {
        unsigned char c = (unsigned char)src[i];
        if (c == '\"') { dst[j++] = '\\'; dst[j++] = '\"'; }
        else if (c == '\\') { dst[j++] = '\\'; dst[j++] = '\\'; }
        else if (c == '\n') { dst[j++] = '\\'; dst[j++] = 'n'; }
        else if (c == '\r') { dst[j++] = '\\'; dst[j++] = 'r'; }
        else if (c == '\t') { dst[j++] = '\\'; dst[j++] = 't'; }
        else if (c >= 32) { dst[j++] = (char)c; }
    }
    dst[j] = '\0';
}

static int json_get_string(const char *json, const char *key, char *out, size_t out_sz) {
    char pat[128];
    snprintf(pat, sizeof(pat), "\"%s\"", key);
    const char *p = strstr(json, pat);
    if (!p) return 0;
    p = strchr(p + strlen(pat), ':');
    if (!p) return 0;
    p++;
    while (*p && isspace((unsigned char)*p)) p++;
    if (*p != '\"') {
        size_t i = 0;
        while (*p && *p != ',' && *p != '}' && !isspace((unsigned char)*p) && i + 1 < out_sz) {
            out[i++] = *p++;
        }
        out[i] = '\0';
        return i > 0;
    }
    p++;
    size_t j = 0;
    while (*p && *p != '\"' && j + 1 < out_sz) {
        if (*p == '\\' && *(p + 1)) {
            p++;
            if (*p == 'n') out[j++] = '\n';
            else if (*p == 't') out[j++] = '\t';
            else out[j++] = *p;
        } else {
            out[j++] = *p;
        }
        p++;
    }
    out[j] = '\0';
    return 1;
}

static void str_to_lower(const char *src, char *dst, size_t dst_sz) {
    size_t i = 0;
    for (; src[i] && i + 1 < dst_sz; i++) {
        dst[i] = (char)tolower((unsigned char)src[i]);
    }
    dst[i] = '\0';
}

static void format_power(double exp_val, char *buf, size_t sz) {
    double r = round(exp_val);
    if (fabs(exp_val - r) < 1e-9) {
        int w = (int)r;
        if (w == 0) snprintf(buf, sz, "1");
        else if (w == 1) snprintf(buf, sz, "n");
        else snprintf(buf, sz, "n^%d", w);
    } else {
        snprintf(buf, sz, "n^%.3f", exp_val);
    }
}

static int solve_master_theorem(const char *query, char *out, size_t out_sz) {
    char q_low[2048];
    str_to_lower(query, q_low, sizeof(q_low));

    const char *t_pos = strstr(q_low, "t(n)");
    if (!t_pos) return 0;
    const char *eq = strchr(t_pos, '=');
    if (!eq) return 0;
    eq++;
    while (*eq && isspace((unsigned char)*eq)) eq++;

    int a = 1;
    if (isdigit((unsigned char)*eq)) {
        a = (int)strtol(eq, (char **)&eq, 10);
    }
    while (*eq && (*eq == '*' || isspace((unsigned char)*eq))) eq++;
    if (strncmp(eq, "t(n/", 4) != 0) return 0;
    eq += 4;

    int b = (int)strtol(eq, (char **)&eq, 10);
    const char *plus = strchr(eq, '+');
    if (!plus) return 0;
    plus++;
    while (*plus && isspace((unsigned char)*plus)) plus++;

    if (a < 1 || b <= 1) {
        snprintf(out, out_sz, "Master Theorem requires a >= 1 and b > 1.");
        return 1;
    }

    char fn_clean[256];
    size_t k_idx = 0;
    for (const char *p = plus; *p && k_idx + 1 < sizeof(fn_clean); p++) {
        if (!isspace((unsigned char)*p)) fn_clean[k_idx++] = *p;
    }
    fn_clean[k_idx] = '\0';

    double k = -999.0;
    if (strcmp(fn_clean, "1") == 0 || strcmp(fn_clean, "c") == 0 || strcmp(fn_clean, "const") == 0) {
        k = 0.0;
    } else if (strcmp(fn_clean, "n") == 0 || strcmp(fn_clean, "n^1") == 0) {
        k = 1.0;
    } else if (strcmp(fn_clean, "sqrt(n)") == 0 || strcmp(fn_clean, "n^0.5") == 0) {
        k = 0.5;
    } else if (strncmp(fn_clean, "n^", 2) == 0) {
        k = strtod(fn_clean + 2, NULL);
    }

    double crit = log((double)a) / log((double)b);
    if (k < -900.0) {
        snprintf(out, out_sz,
                 "Parsed a = %d, b = %d, f(n) = %s. Compare log_%d(%d) = %.3f with f(n).",
                 a, b, plus, b, a, crit);
        return 1;
    }

    char pow_k[64], pow_crit[64];
    format_power(k, pow_k, sizeof(pow_k));
    format_power(crit, pow_crit, sizeof(pow_crit));

    if (crit > k + 1e-9) {
        snprintf(out, out_sz,
                 "%s — Master Theorem Derivation:\n"
                 "• Recurrence: T(n) = %dT(n/%d) + %s\n"
                 "• Parameters: a = %d, b = %d, k = %g (f(n) = Θ(%s))\n"
                 "• Critical Exponent: log_%d(%d) = %.4f\n\n"
                 "Verdict — Case 1 (log_b(a) > k): T(n) = Θ(%s)",
                 AI_MENTOR_NAME, a, b, plus, a, b, k, pow_k, b, a, crit, pow_crit);
    } else if (fabs(crit - k) <= 1e-9) {
        snprintf(out, out_sz,
                 "%s — Master Theorem Derivation:\n"
                 "• Recurrence: T(n) = %dT(n/%d) + %s\n"
                 "• Parameters: a = %d, b = %d, k = %g (f(n) = Θ(%s))\n"
                 "• Critical Exponent: log_%d(%d) = %.4f\n\n"
                 "Verdict — Case 2 (log_b(a) = k): T(n) = Θ(%s%slog n)",
                 AI_MENTOR_NAME, a, b, plus, a, b, k, pow_k, b, a, crit,
                 (k == 0.0 ? "" : pow_k), (k == 0.0 ? "" : " "));
    } else {
        snprintf(out, out_sz,
                 "%s — Master Theorem Derivation:\n"
                 "• Recurrence: T(n) = %dT(n/%d) + %s\n"
                 "• Parameters: a = %d, b = %d, k = %g (f(n) = Θ(%s))\n"
                 "• Critical Exponent: log_%d(%d) = %.4f\n\n"
                 "Verdict — Case 3 (log_b(a) < k): T(n) = Θ(%s)",
                 AI_MENTOR_NAME, a, b, plus, a, b, k, pow_k, b, a, crit, pow_k);
    }
    return 1;
}

static int query_gemini_api(const char *question, char *reply_out, size_t out_sz) {
    const char *env_key = getenv("GEMINI_API_KEY");
    const char *api_key = (env_key && strlen(env_key) > 5) ? env_key : DEFAULT_GEMINI_KEY;

    char esc_q[4096];
    json_escape(question, esc_q, sizeof(esc_q));

    char payload[8192];
    snprintf(payload, sizeof(payload),
             "{\"contents\":[{\"parts\":[{\"text\":\"You are %s, a Computer Science Professor teaching Design & Analysis of Algorithms (DAA). Provide a thorough, clear explanation with asymptotic complexities and a C code example:\\n\\nStudent Question: %s\"}]}]}",
             AI_MENTOR_NAME, esc_q);

    FILE *tmp = fopen("/tmp/algonoir_req.json", "w");
    if (!tmp) return 0;
    fputs(payload, tmp);
    fclose(tmp);

    char cmd[1024];
    snprintf(cmd, sizeof(cmd),
             "curl -s -m 12 -X POST "
             "\"https://generativelanguage.googleapis.com/v1beta/models/gemini-2.5-flash:generateContent?key=%s\" "
             "-H \"Content-Type: application/json\" "
             "-d @/tmp/algonoir_req.json",
             api_key);

    FILE *pipe = popen(cmd, "r");
    if (!pipe) return 0;

    char resp[32768];
    size_t n = fread(resp, 1, sizeof(resp) - 1, pipe);
    resp[n] = '\0';
    pclose(pipe);

    return json_get_string(resp, "text", reply_out, out_sz);
}

static void handle_chat_query(const char *msg, char *badge_out, size_t b_sz, char *reply_out, size_t r_sz) {
    if (solve_master_theorem(msg, reply_out, r_sz)) {
        snprintf(badge_out, b_sz, "%s • Symbolic Solver", AI_MENTOR_NAME);
        return;
    }

    if (query_gemini_api(msg, reply_out, r_sz)) {
        snprintf(badge_out, b_sz, "%s • AI Mentor (C Backend)", AI_MENTOR_NAME);
        return;
    }

    snprintf(badge_out, b_sz, "%s • %s", AI_MENTOR_NAME, AI_MENTOR_ROLE);
    snprintf(reply_out, r_sz,
             "Hello! I'm %s, your DAA Study Mentor running on a native C HTTP server. "
             "Ask me any recurrence like T(n) = 4T(n/2) + n^2 or explore all 10 DAA Chapters in the sidebar!",
             AI_MENTOR_NAME);
}

static void send_http(int fd, const char *status, const char *ctype, const char *body, size_t len) {
    char header[512];
    int hlen = snprintf(header, sizeof(header),
                        "HTTP/1.1 %s\r\n"
                        "Content-Type: %s\r\n"
                        "Content-Length: %zu\r\n"
                        "Connection: close\r\n\r\n",
                        status, ctype, len);
    send(fd, header, (size_t)hlen, 0);
    send(fd, body, len, 0);
}

static char *replace_str(const char *orig, const char *rep, const char *with) {
    if (!orig || !rep) return NULL;
    size_t len_rep = strlen(rep);
    if (len_rep == 0) return strdup(orig);
    size_t len_with = strlen(with);

    const char *ins = orig;
    size_t count = 0;
    for (const char *tmp = strstr(ins, rep); tmp; tmp = strstr(tmp + len_rep, rep)) {
        count++;
    }

    char *result = malloc(strlen(orig) + (len_with - len_rep) * count + 1);
    if (!result) return NULL;

    char *dst = result;
    while (count--) {
        const char *p = strstr(ins, rep);
        size_t front = (size_t)(p - ins);
        memcpy(dst, ins, front);
        dst += front;
        memcpy(dst, with, len_with);
        dst += len_with;
        ins = p + len_rep;
    }
    strcpy(dst, ins);
    return result;
}

static void serve_index_html(int fd) {
    char path1[1200];
    snprintf(path1, sizeof(path1), "%s/templates/index.html", EXE_DIR);

    FILE *f = fopen("templates/index.html", "rb");
    if (!f) f = fopen(path1, "rb");
    if (!f) {
        const char *err = "<h1>templates/index.html not found</h1><p>Make sure the templates/ folder is next to ./algonoir</p>";
        send_http(fd, "404 Not Found", "text/html; charset=utf-8", err, strlen(err));
        return;
    }
    fseek(f, 0, SEEK_END);
    long fsize = ftell(f);
    fseek(f, 0, SEEK_SET);

    char *html = malloc((size_t)fsize + 1);
    fread(html, 1, (size_t)fsize, f);
    html[fsize] = '\0';
    fclose(f);

    char *s1 = replace_str(html, "{{ mentor_name }}", AI_MENTOR_NAME);
    free(html);
    char *s2 = replace_str(s1, "{{ mentor_role }}", AI_MENTOR_ROLE);
    free(s1);
    char *s3 = replace_str(s2, "{{ youtube_url }}", YOUTUBE_STUDY_URL);
    free(s2);

    const char *ch_start = strstr(DAA_CONTENT_JSON, "\"chapters\":") + 11;
    const char *qz_key = strstr(DAA_CONTENT_JSON, ",\"quiz\":");
    size_t ch_len = (size_t)(qz_key - ch_start);
    char *ch_json = malloc(ch_len + 1);
    memcpy(ch_json, ch_start, ch_len);
    ch_json[ch_len] = '\0';

    const char *qz_start = qz_key + 8;
    size_t qz_len = strlen(qz_start) - 1;
    char *qz_json = malloc(qz_len + 1);
    memcpy(qz_json, qz_start, qz_len);
    qz_json[qz_len] = '\0';

    char *s4 = replace_str(s3, "{{ initial_chapters | tojson }}", ch_json);
    free(s3); free(ch_json);
    char *final_html = replace_str(s4, "{{ initial_quiz | tojson }}", qz_json);
    free(s4); free(qz_json);

    send_http(fd, "200 OK", "text/html; charset=utf-8", final_html, strlen(final_html));
    free(final_html);
}

static void *client_worker(void *arg) {
    int fd = *(int *)arg;
    free(arg);

    char *req = malloc(MAX_REQ_SIZE);
    if (!req) { close(fd); return NULL; }
    ssize_t r = recv(fd, req, MAX_REQ_SIZE - 1, 0);
    if (r <= 0) { free(req); close(fd); return NULL; }
    req[r] = '\0';

    char method[16] = {0}, path[256] = {0};
    sscanf(req, "%15s %255s", method, path);

    const char *body = strstr(req, "\r\n\r\n");
    body = body ? body + 4 : "";

    if (strcmp(method, "GET") == 0 && strcmp(path, "/") == 0) {
        serve_index_html(fd);
    } else if (strcmp(method, "GET") == 0 && strcmp(path, "/api/content") == 0) {
        send_http(fd, "200 OK", "application/json; charset=utf-8", DAA_CONTENT_JSON, strlen(DAA_CONTENT_JSON));
    } else if (strcmp(method, "POST") == 0 && strcmp(path, "/api/chat") == 0) {
        char msg[2048] = {0};
        if (!json_get_string(body, "message", msg, sizeof(msg)) || strlen(msg) == 0) {
            const char *err = "{\"error\":\"Please enter or speak a question first.\"}";
            send_http(fd, "400 Bad Request", "application/json; charset=utf-8", err, strlen(err));
        } else {
            char badge[256], reply[8192], esc_b[512], esc_r[16384], resp[17408];
            handle_chat_query(msg, badge, sizeof(badge), reply, sizeof(reply));
            json_escape(badge, esc_b, sizeof(esc_b));
            json_escape(reply, esc_r, sizeof(esc_r));
            int n = snprintf(resp, sizeof(resp), "{\"badge\":\"%s\",\"reply\":\"%s\"}", esc_b, esc_r);
            send_http(fd, "200 OK", "application/json; charset=utf-8", resp, (size_t)n);
        }
    } else if (strcmp(method, "POST") == 0 && strcmp(path, "/api/master") == 0) {
        char sa[32] = "2", sb[32] = "2", sk[32] = "1";
        json_get_string(body, "a", sa, sizeof(sa));
        json_get_string(body, "b", sb, sizeof(sb));
        json_get_string(body, "k", sk, sizeof(sk));
        int a = atoi(sa); if (a < 1) a = 2;
        int b = atoi(sb); if (b < 2) b = 2;
        double k = atof(sk);

        char query[128], res[2048], esc_res[4096], resp[4352];
        snprintf(query, sizeof(query), "T(n) = %dT(n/%d) + n^%g", a, b, k);
        solve_master_theorem(query, res, sizeof(res));
        json_escape(res, esc_res, sizeof(esc_res));
        int n = snprintf(resp, sizeof(resp), "{\"result\":\"%s\"}", esc_res);
        send_http(fd, "200 OK", "application/json; charset=utf-8", resp, (size_t)n);
    } else {
        const char *nf = "{\"error\":\"Not Found\"}";
        send_http(fd, "404 Not Found", "application/json; charset=utf-8", nf, strlen(nf));
    }

    free(req);
    close(fd);
    return NULL;
}

int main(int argc, char **argv) {
    if (argc > 0 && argv[0]) {
        char tmp[1024];
        strncpy(tmp, argv[0], sizeof(tmp) - 1);
        tmp[sizeof(tmp) - 1] = '\0';
        char *d = dirname(tmp);
        if (d) {
            strncpy(EXE_DIR, d, sizeof(EXE_DIR) - 1);
            EXE_DIR[sizeof(EXE_DIR) - 1] = '\0';
        }
    }

    const char *port_env = getenv("PORT");
    int port = port_env ? atoi(port_env) : DEFAULT_PORT;

    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) { perror("socket"); return 1; }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons((uint16_t)port);

    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind");
        close(server_fd);
        return 1;
    }
    if (listen(server_fd, 64) < 0) {
        perror("listen");
        close(server_fd);
        return 1;
    }

    printf("========================================================================\n");
    printf("ALGO.NOIR (Pure C Edition) — %s & Dr. Sandeep Kumain\n", AI_MENTOR_NAME);
    printf("  Local Browser : http://127.0.0.1:%d\n", port);
    printf("========================================================================\n");
    fflush(stdout);

    while (1) {
        struct sockaddr_in cli;
        socklen_t cli_len = sizeof(cli);
        int cfd = accept(server_fd, (struct sockaddr *)&cli, &cli_len);
        if (cfd < 0) continue;

        int *pfd = malloc(sizeof(int));
        *pfd = cfd;
        pthread_t tid;
        if (pthread_create(&tid, NULL, client_worker, pfd) == 0) {
            pthread_detach(tid);
        } else {
            free(pfd);
            close(cfd);
        }
    }
    close(server_fd);
    return 0;
}
