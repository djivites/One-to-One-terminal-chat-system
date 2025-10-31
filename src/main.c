
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <time.h>

#include "auth.h"
#include "fifo_utils.h"
#include "messaging.h"
#include "non_blocking.h"
#include "scheduler.h"
#include "file_transfer.h"
#include "notifications.h"
#include "chat_logging.h"
#include "chat_termination.h"
#include "error_handler.h"

/* ---------- Global varaibles---------- */
pid_t friend_pid = -1;
volatile sig_atomic_t keep_running = 1;
int sig_pipe[2]; // self-pipe for signal wakeup

/* ---------- Signal varaibles ---------- */
void handle_sigint(int sig) {
    (void)sig;
    keep_running = 0;
    write(sig_pipe[1], "x", 1);
}

void handle_sigusr1(int sig) {
    (void)sig;
}

/* ---------- Utilties ---------- */
static char *trim_whitespace(char *s) {
    if (!s) return s;
    while (*s && (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n')) s++;
    if (*s == '\0') return s;
    char *end = s + strlen(s) - 1;
    while (end > s && (*end == ' ' || *end == '\t' || *end == '\r' || *end == '\n')) {
        *end = '\0';
        end--;
    }
    return s;
}

void display_previous_conversation(const char *username, const char *friend) {
    char path[256];
    snprintf(path, sizeof(path), "logs/chat_%s_%s.log", username, friend);
    FILE *log_fp = fopen(path, "r");
    if (!log_fp) {
        return;
    }
    char line[1024];
    printf("[INFO] Previous conversation with %s:\n", friend);
    while (fgets(line, sizeof(line), log_fp)) {
        fputs(line, stdout);
    }
    fclose(log_fp);
}

/* ---------- non-blocking callbacks ---------- */

/* Handle incoming messages from friend */
void handle_incoming_data(ChatContext *ctx, char *buffer, int n) {
    // Detect peer exit (friend closed their FIFO)
    if (detect_peer_exit(n)) {
        return;
    }
    
    if (n > 0) {
        buffer[n] = '\0';
        if (strncmp(buffer, "[PID]", 5) == 0) {
            sscanf(buffer + 5, "%d", &friend_pid);
            printf("[INFO] You are now chatting with %s\nYou: ", ctx->friend);
        }
        else if (strncmp(buffer, "[FILE_OFFER]", 12) == 0) {
            char fname[256];
            sscanf(buffer, "[FILE_OFFER] %255s", fname);
            printf("\r\033[K[INFO] %s wants to send you a file: %s\n", ctx->friend, fname);
            printf("[INFO] Type /recvfile <save_as_name>(different name) to save the file.\nYou: ");
        }
        else if (strncmp(buffer, "[EOF_TRANSFER]", 14) == 0) {
            /* handled in file_transfer.c */
        }
        else {
            if (notifications_enabled()) beep_alert();
            printf("\r\033[K%s: %s\nYou: ", ctx->friend, buffer);
            if (ctx->log_fp) log_message(ctx->log_fp, ctx->friend, buffer);
        }
        fflush(stdout);
    }
}

/* Handle user commands and messages */
void handle_user_command(ChatContext *ctx, char *buffer) {
    buffer[strcspn(buffer, "\n")] = '\0';

    if (strcmp(buffer, "/exit") == 0) {
        keep_running = 0;
        return;
    }
    else if (strncmp(buffer, "/sendfile ", 10) == 0) {
      char *filename = buffer + 10;
      
      // Check if file exists BEFORE sending notification
      if (access(filename, F_OK) != 0) {
          fprintf(stderr, "[ERROR] File '%s' does not exist\n", filename);
          printf("You: ");
          fflush(stdout);
      } else {
          char notify[300];
          snprintf(notify, sizeof(notify), "[FILE_OFFER] %s", filename);
          write(ctx->fd_write, notify, strlen(notify));
          send_file(filename, ctx->friend_file_fifo_path, ctx->log_fp);
          printf("You: ");
      }
  }
    else if (strncmp(buffer, "/recvfile ", 10) == 0) {
        char *outfile = buffer + 10;
        receive_file(outfile, ctx->file_fifo_path, ctx->log_fp);
        printf("You: ");
    }
    else if (strncmp(buffer, "/schedule", 9) == 0) {
        unsigned int delay;
        char msg[1024];
        if (sscanf(buffer, "/schedule %u %[^\n]", &delay, msg) == 2) {
            schedule_message(ctx->friend_fifo_path, msg, delay);
            if (ctx->log_fp) log_message(ctx->log_fp, "You", msg);
            if (friend_pid > 0 && notifications_enabled()) send_alert(friend_pid);
        } else {
            printf("[ERROR] Usage: /schedule <seconds> <message>\n");
        }
        printf("You: ");
    }
    else if (strncmp(buffer, "/notify", 7) == 0) {
        if (strcmp(buffer, "/notify on") == 0) {
            enable_notifications();
        } else if (strcmp(buffer, "/notify off") == 0) {
            disable_notifications();
        } else {
            printf("[INFO] Usage: /notify on or /notify off\n");
            printf("[INFO] Current status: %s\n",
                   notifications_enabled() ? "enabled" : "disabled");
        }
        printf("You: ");
    }
    else {
        send_message(ctx->fd_write, buffer);
        if (ctx->log_fp) log_message(ctx->log_fp, "You", buffer);
        if (friend_pid > 0 && notifications_enabled()) send_alert(friend_pid);
        printf("You: ");
    }
    fflush(stdout);
}

/* ---------- main---------- */
int main() {
    /* --- Setup Signal Handling --- */
    if (pipe(sig_pipe) == -1) { perror("pipe"); exit(1); }
    fcntl(sig_pipe[1], F_SETFL, O_NONBLOCK);
    signal(SIGINT, handle_sigint);
    signal(SIGUSR1, handle_sigusr1);
    setup_signal_handler();

    /* --- authentication --- */
    char username_raw[50], password_raw[50], friend_raw[50];
    char username[50], password[50], friend[50];
    char fifo_path[100], friend_fifo_path[100];
    char file_fifo_path[100], friend_file_fifo_path[100];

    char choice;
    printf("Do you want to (l)ogin or (s)ignup? [l/s]: ");
    if (scanf(" %c", &choice) != 1) {
        handle_nonfatal_error("Invalid choice");
        return 1;
    }
    getchar();

    if (choice != 'l' && choice != 's') {
        handle_nonfatal_error("Invalid choice");
        return 1;
    }

    printf("Enter username: ");
    if (!fgets(username_raw, sizeof(username_raw), stdin)) {
        handle_nonfatal_error("Failed to read username");
        return 1;
    }
    username_raw[strcspn(username_raw, "\n")] = '\0';
    strncpy(username, trim_whitespace(username_raw), sizeof(username));
    username[sizeof(username)-1] = '\0';

    printf("Enter password: ");
    if (!fgets(password_raw, sizeof(password_raw), stdin)) {
        handle_nonfatal_error("Failed to read password");
        return 1;
    }
    password_raw[strcspn(password_raw, "\n")] = '\0';
    strncpy(password, trim_whitespace(password_raw), sizeof(password));
    password[sizeof(password)-1] = '\0';

    if (choice == 'l') {
        if (!login_user(username, password)) {
            handle_context_error("Login failed", "Invalid credentials");
            return 1;
        }
    } else {
        if (!signup_user(username, password)) {
            handle_context_error("Signup failed", "Username may exist");
            return 1;
        }
        printf("[INFO] Signup successful.\n");
    }

    /* --- FIFO Setup --- */
    snprintf(fifo_path, sizeof(fifo_path), "/tmp/%s_fifo", username);
    snprintf(file_fifo_path, sizeof(file_fifo_path), "/tmp/%s_file_fifo", username);

    if (create_fifo(fifo_path) != 0 || create_fifo(file_fifo_path) != 0) {
        handle_fatal_error("Failed to create FIFO");
        return 1;
    }
    printf("[INFO] Logged in as %s. FIFO created at %s\n", username, fifo_path);

    printf("Enter friend's username to chat with: ");
    if (!fgets(friend_raw, sizeof(friend_raw), stdin)) {
        handle_nonfatal_error("Failed to read friend's username");
        unlink(fifo_path);
        unlink(file_fifo_path);
        return 1;
    }
    friend_raw[strcspn(friend_raw, "\n")] = '\0';
    strncpy(friend, trim_whitespace(friend_raw), sizeof(friend));
    friend[sizeof(friend)-1] = '\0';

    if (strcmp(friend, username) == 0) {
        handle_context_error("Chat error", "You cannot chat with yourself");
        unlink(fifo_path);
        unlink(file_fifo_path);
        return 1;
    }

    snprintf(friend_fifo_path, sizeof(friend_fifo_path), "/tmp/%s_fifo", friend);
    snprintf(friend_file_fifo_path, sizeof(friend_file_fifo_path), "/tmp/%s_file_fifo", friend);

    if (access(friend_fifo_path, F_OK) == -1 || access(friend_file_fifo_path, F_OK) == -1) {
        handle_context_error("Not online", friend);
        unlink(fifo_path);
        unlink(file_fifo_path);
        return 1;
    } else {
        printf("[INFO] '%s' is online but hasn't joined your chat yet. Waiting up to 10 seconds...\n", friend);
    }

    int fd_read = open(fifo_path, O_RDONLY | O_NONBLOCK);
    int fd_dummy = open(fifo_path, O_WRONLY | O_NONBLOCK);

    if (fd_read == -1 || fd_dummy == -1) {
        handle_fatal_error("Failed to open your FIFOs");
        unlink(fifo_path);
        unlink(file_fifo_path);
        return 1;
    }

    int fd_write = -1;
    time_t start = time(NULL);
    while (time(NULL) - start < 10) {
        fd_write = open(friend_fifo_path, O_WRONLY | O_NONBLOCK);
        if (fd_write != -1) break;
        usleep(200000);
    }

    if (fd_write == -1) {
        handle_context_error("Error", "Friend did not join within timeout");
        close(fd_read);
        close(fd_dummy);
        unlink(fifo_path);
        unlink(file_fifo_path);
        return 1;
    }

    if (access(friend_file_fifo_path, F_OK) == -1) {
        handle_context_error("Error", "Friend's file FIFO not found");
        close(fd_read);
        close(fd_dummy);
        close(fd_write);
        unlink(fifo_path);
        unlink(file_fifo_path);
        return 1;
    }

    char pid_msg[50];
    snprintf(pid_msg, sizeof(pid_msg), "[PID] %d", getpid());
    write(fd_write, pid_msg, strlen(pid_msg));

    FILE *log_fp = open_log_file(username, friend);
    display_previous_conversation(username, friend);

    /* --- Create Chat Context --- */
    ChatContext ctx;
    ctx.fd_read = fd_read;
    ctx.fd_write = fd_write;
    ctx.username = username;
    ctx.friend = friend;
    ctx.friend_fifo_path = friend_fifo_path;
    ctx.friend_file_fifo_path = friend_file_fifo_path;
    ctx.file_fifo_path = file_fifo_path;
    ctx.log_fp = log_fp;

    /* --- Start Non-Blocking Chat Loop --- */
    non_blocking_chat(&ctx, handle_user_command, handle_incoming_data);

    /* --- Cleanup --- */
    terminate_chat(fd_read, fd_write, fifo_path);
    if (unlink(file_fifo_path) == -1 && errno != ENOENT)
        perror("unlink");
    close(fd_dummy);
    if (log_fp) close_log_file(log_fp);

    return 0;
}
