#ifndef INSTALLER_ACCOUNT_H
#define INSTALLER_ACCOUNT_H

#include <SDL3/SDL.h>

enum { ACCOUNT_FIELD_COUNT = 2, ACCOUNT_TEXT_CAPACITY = 128 };

typedef enum {
    ACCOUNT_USERNAME,
    ACCOUNT_PASSWORD,
} AccountFieldId;

typedef struct {
    char text[ACCOUNT_TEXT_CAPACITY];
    size_t cursor;
    size_t anchor;
    char before[ACCOUNT_TEXT_CAPACITY];
    char selection[ACCOUNT_TEXT_CAPACITY];
    char after[ACCOUNT_TEXT_CAPACITY];
    char review[ACCOUNT_TEXT_CAPACITY];
} AccountField;

typedef struct {
    AccountField fields[ACCOUNT_FIELD_COUNT];
} Account;

typedef enum {
    ACCOUNT_VALID,
    ACCOUNT_INCOMPLETE,
    ACCOUNT_BAD_USERNAME,
} AccountValidation;

void account_insert(AccountField *field, const char *text);
void account_key(AccountField *field, SDL_Keycode key, SDL_Keymod mod, bool secret);
void account_prepare(AccountField *field, bool secret);
AccountValidation account_validate(const Account *account);

#endif
