#ifndef AUTH_H
#define AUTH_H

int user_exists(const char *username);
int signup_user(const char *username, const char *password);
int login_user(const char *username, const char *password);

#endif

