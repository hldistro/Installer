#include "account.h"

#include <utf8proc.h>

static size_t previous_character(const char *text, size_t position)
{
    if (!position) return 0;
    --position;
    while (position && ((unsigned char)text[position] & 0xC0) == 0x80) --position;
    return position;
}

static size_t next_character(const char *text, size_t position)
{
    if (!text[position]) return position;
    ++position;
    while (text[position] && ((unsigned char)text[position] & 0xC0) == 0x80) ++position;
    return position;
}

static void delete_selection(AccountField *field)
{
    size_t start = SDL_min(field->cursor, field->anchor);
    size_t end = SDL_max(field->cursor, field->anchor);
    SDL_memmove(field->text + start, field->text + end, SDL_strlen(field->text + end) + 1);
    field->cursor = field->anchor = start;
}

void account_insert(AccountField *field, const char *text)
{
    char input[ACCOUNT_TEXT_CAPACITY];
    size_t used = 0;
    while (*text) {
        utf8proc_int32_t codepoint;
        utf8proc_ssize_t bytes = utf8proc_iterate((const utf8proc_uint8_t *)text, -1, &codepoint);
        if (bytes <= 0) return;
        if (codepoint >= 32 && codepoint != 127 && used + (size_t)bytes < sizeof(input)) {
            SDL_memcpy(input + used, text, (size_t)bytes);
            used += (size_t)bytes;
        }
        text += bytes;
    }
    if (!used) return;
    size_t start = SDL_min(field->cursor, field->anchor);
    size_t end = SDL_max(field->cursor, field->anchor);
    size_t length = SDL_strlen(field->text);
    if (length - (end - start) + used >= sizeof(field->text)) return;
    delete_selection(field);
    SDL_memmove(field->text + start + used, field->text + start, length - end + 1);
    SDL_memcpy(field->text + start, input, used);
    field->cursor = field->anchor = start + used;
}

void account_key(AccountField *field, SDL_Keycode key, SDL_Keymod mod, bool secret)
{
    bool control = (mod & SDL_KMOD_CTRL) != 0;
    bool shift = (mod & SDL_KMOD_SHIFT) != 0;
    size_t length = SDL_strlen(field->text);
    if (control && key == SDLK_A) {
        field->anchor = 0;
        field->cursor = length;
    } else if (control && key == SDLK_V) {
        char *clipboard = SDL_GetClipboardText();
        if (clipboard) {
            account_insert(field, clipboard);
            SDL_free(clipboard);
        }
    } else if (control && (key == SDLK_C || key == SDLK_X) && !secret) {
        size_t start = SDL_min(field->cursor, field->anchor);
        size_t end = SDL_max(field->cursor, field->anchor);
        if (end > start) {
            char copy[ACCOUNT_TEXT_CAPACITY];
            SDL_memcpy(copy, field->text + start, end - start);
            copy[end - start] = '\0';
            if (SDL_SetClipboardText(copy) && key == SDLK_X) delete_selection(field);
        }
    } else if (key == SDLK_BACKSPACE || key == SDLK_DELETE) {
        if (field->cursor == field->anchor) {
            field->anchor = key == SDLK_BACKSPACE ? previous_character(field->text, field->cursor)
                                                  : next_character(field->text, field->cursor);
        }
        delete_selection(field);
    } else if (key == SDLK_LEFT || key == SDLK_RIGHT || key == SDLK_HOME || key == SDLK_END) {
        if (!shift && field->cursor != field->anchor && (key == SDLK_LEFT || key == SDLK_RIGHT)) {
            field->cursor = key == SDLK_LEFT ? SDL_min(field->cursor, field->anchor)
                                             : SDL_max(field->cursor, field->anchor);
        } else if (key == SDLK_LEFT) {
            field->cursor = previous_character(field->text, field->cursor);
        } else if (key == SDLK_RIGHT) {
            field->cursor = next_character(field->text, field->cursor);
        } else {
            field->cursor = key == SDLK_HOME ? 0 : length;
        }
        if (!shift) field->anchor = field->cursor;
    }
}

static void append_display(char *output, size_t capacity, const char *text, size_t start, size_t end, bool secret)
{
    size_t used = SDL_strlen(output);
    while (start < end) {
        size_t next = next_character(text, start);
        const char *value = secret ? "•" : text + start;
        size_t bytes = secret ? SDL_strlen("•") : next - start;
        if (used + bytes >= capacity) return;
        SDL_memcpy(output + used, value, bytes);
        used += bytes;
        output[used] = '\0';
        start = next;
    }
}

void account_prepare(AccountField *field, bool secret)
{
    field->before[0] = field->selection[0] = field->after[0] = '\0';
    field->review[0] = '\0';
    if (!secret) {
        size_t end = 0;
        for (int i = 0; i < 36 && field->text[end]; ++i) end = next_character(field->text, end);
        SDL_memcpy(field->review, field->text, end);
        field->review[end] = '\0';
        if (field->text[end]) SDL_strlcat(field->review, "…", sizeof(field->review));
    }
    size_t start = SDL_min(field->cursor, field->anchor);
    size_t end = SDL_max(field->cursor, field->anchor);
    size_t visible_start = field->cursor;
    for (int i = 0; i < 20 && visible_start > 0; ++i) visible_start = previous_character(field->text, visible_start);
    size_t visible_end = visible_start;
    for (int i = 0; i < 28 && field->text[visible_end]; ++i) visible_end = next_character(field->text, visible_end);
    start = SDL_clamp(start, visible_start, visible_end);
    end = SDL_clamp(end, visible_start, visible_end);
    append_display(field->before, sizeof(field->before), field->text, visible_start, start, secret);
    append_display(field->selection, sizeof(field->selection), field->text, start, end, secret);
    append_display(field->after, sizeof(field->after), field->text, end, visible_end, secret);
}

AccountValidation account_validate(const Account *account)
{
    const char *username = account->fields[ACCOUNT_USERNAME].text;
    if (!username[0] || !account->fields[ACCOUNT_PASSWORD].text[0]) return ACCOUNT_INCOMPLETE;
    if (!(*username >= 'a' && *username <= 'z') || SDL_strlen(username) > 31) return ACCOUNT_BAD_USERNAME;
    for (const char *p = username; *p; ++p) {
        if (!((*p >= 'a' && *p <= 'z') || (*p >= '0' && *p <= '9') || *p == '_' || *p == '-'))
            return ACCOUNT_BAD_USERNAME;
    }
    return ACCOUNT_VALID;
}
