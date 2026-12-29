#include "messages/messages.h"
#include "module/imports.h"

#define CHAIN_FRAME 1
#define CHAIN_NOTIFICATION 20

// Values of CHAIN_NOTIFICATION.
#define NOTIFY_FLIGHT_LOAD 0x25 // Data is the file.
#define NOTIFY_FLIGHT_SAVE 0x26 // Data is the file.
#define NOTIFY_SHUTDOWN 0x37
#define NOTIFY_MESSAGE_END 0x50 // Data is the node of the message.

// AWIND::window_flags
#define WINDOW_VISIBLE 0x80000000
#define WINDOW_UNDOCKED 0x40000000

#define IDS_WINDOW_TITLE 0x9500
#define MESSAGE_FONT 1
#define BORDER 4

#define IS_SCROLLING_TYPE(type) ((type) == 3 || (type) == 6 || (type) == 1 || (type) == 2)

typedef struct Message {
    char* text;
    unsigned length;
    int type;
    int scrolling;
    unsigned startTime; // Milliseconds
    unsigned duration; // Milliseconds, 0 if the message scrolls.
    int redraw;
    PIXPOINT size;
    int position; // Left edge while scrolling.
} Message;
typedef char CheckMessage[sizeof(Message) == 0x28 ? 1 : -1];

void CloseMessageWindow(void);
void MeasureText(char* text, unsigned length, PIXPOINT* size);
void HandleNotification(unsigned notification, unsigned data);
void HandleFrame(unsigned value, unsigned data);
void ClearWindow(void);
void ScrollMessage(void);
void DrawMessage(void);
int FindWordEnd(char* text, unsigned* position);
ListNode* CreateMessage(char* text, int type, unsigned duration);
List* SplitMessage(char* text, int type, unsigned duration);
char* CollectText(char* shown, char* text, int type);
void AppendMessage(char* text, int type, unsigned duration);
void FreeMessage(ListNode* node);
void SaveWindow(const FlightFile* file);
void LoadWindow(const FlightFile* file);

// GLOBAL: WINMSG 0x20ae4060
unsigned long g_textColors[MESSAGE_TYPE_COUNT] = { 0, 0x6a, 0x75, 0x75, 0x75, 0x6a, 0x6a };

// GLOBAL: WINMSG 0x20ae407c
unsigned long g_backgroundColor = 1;

// GLOBAL: WINMSG 0x20ae4080
FlightVariable g_windowVariables[] = {
    { "Undocked", offsetof(AWIND, window_flags), VARIABLE_RECORD, VARIABLE_FLAG_INT, WINDOW_UNDOCKED },
    { "ScreenUniCoords", offsetof(AWIND, screen_uni), VARIABLE_RECORD, VARIABLE_INT_ARRAY, 4 },
    { "UndocCoords", offsetof(AWIND, undoc_pix), VARIABLE_RECORD, VARIABLE_INT_ARRAY, 4 },
    { 0 }
};

// Text of all messages of a type that belong together.
// GLOBAL: WINMSG 0x20ae4120
char* g_texts[MESSAGE_TYPE_COUNT] = { 0 };

// GLOBAL: WINMSG 0x20ae413c
AWIND* g_window = NULL;

// No function uses these 8 bytes. The type is a guess, the retail layout shows the size.
// GLOBAL: WINMSG 0x20ae4140
PIXPOINT g_unused140 = { 0, 0 };

// GLOBAL: WINMSG 0x20ae4148
List* g_messages = NULL;

// Original: WINMSG.DLL 0x20ae1240
// FUNCTION: WINMSG 0x20ae1240
void ModuleInit(void)
{
    PIXPOINT size;

    ImportTable.api.link->memory_set(g_texts, 0, sizeof(g_texts));
    ImportTable.api.link->memory_alloc(1, sizeof(List), (void**)&g_messages, 0);
    CreateList(g_messages);
    ImportTable.windows.link->createAppWindow(&g_window, (char*)IDS_WINDOW_TITLE, WINDOW_TYPE_MESSAGE);
    g_window->window_flags = 0;
    g_window->screen_uni.x = 64;
    g_window->screen_uni.y = 300;
    g_window->screen_uni.size_x = 8064;
    g_window->screen_uni.size_y = 300;
    g_window->undoc_pix.x = g_window->undoc_pix.y = g_window->undoc_pix.size_x = g_window->undoc_pix.size_y = 0;
    g_window->service_function = 0;
    g_window->layer = 0x5000;
    g_window->offscreen_num = 0;
    g_window->window_flags |= 0x100;
    g_window->bkgnd_color = 0;
    g_window->alpha_image_blend = 1.0;
    g_window->alpha_bkgnd_blend = 0.5;
    ImportTable.api.link->app_window_open(g_window);
    MeasureText("W", 1, &size);
    g_window->min.x = 22;
    g_window->max.x = 0;
    g_window->min.y = size.y + 9;
    g_window->max.y = size.y + 9;
    ImportTable.api.link->app_window_set(g_window);
    ImportTable.events.link->add(CHAIN_FRAME, HandleFrame);
    ImportTable.events.link->add(CHAIN_NOTIFICATION, HandleNotification);
}

// Original: WINMSG.DLL 0x20ae13f0
// FUNCTION: WINMSG 0x20ae13f0
void ModuleDeinit(void)
{
    unsigned i;

    ImportTable.events.link->remove(CHAIN_NOTIFICATION, HandleNotification);
    ImportTable.events.link->remove(CHAIN_FRAME, HandleFrame);
    ClearList(g_messages, FreeMessage);
    DestroyList(g_messages);
    ImportTable.api.link->memory_free((void**)&g_messages);
    for (i = 0; i < MESSAGE_TYPE_COUNT; ++i) {
        if (g_texts[i])
            ImportTable.api.link->memory_free((void**)&g_texts[i]);
    }
}

// Original: WINMSG.DLL 0x20ae1470
// FUNCTION: WINMSG 0x20ae1470
void CloseMessageWindow(void)
{
    ImportTable.api.link->app_window_close(g_window);
    ImportTable.api.link->memory_free((void**)&g_window->window_title);
    ImportTable.windows.link->destroyAppWindow(&g_window);
}

// Measures the whole text, the length is not used.
// Original: WINMSG.DLL 0x20ae14b0
// FUNCTION: WINMSG 0x20ae14b0
void MeasureText(char* text, unsigned length, PIXPOINT* size)
{
    PIXRECT rect;

    rect.left = 0;
    rect.top = 0;
    rect.right = 0x7fff;
    rect.bottom = 0x7fff;
    ImportTable.api.link->app_window_print_clip(g_window, &rect, -1, -1, text, MESSAGE_FONT, 0);
    size->x = rect.right - rect.left;
    size->y = rect.bottom - rect.top;
}

// Shows a text for a time in ticks of 1/18 second. It replaces all messages or is
// appended to those of its type. Returns the node of the last message.
// Original: WINMSG.DLL 0x20ae1510
// FUNCTION: WINMSG 0x20ae1510
ListNode* ShowMessage(char* text, int type, unsigned ticks, int append)
{
    PIXPOINT size;
    ListNode* last;
    unsigned duration;

    if (!g_window)
        return g_messages->tail->previous;
    duration = ticks * 1000 / 18;
    if (!append) {
        if (g_texts[type])
            ImportTable.api.link->memory_free((void**)&g_texts[type]);
        ClearMessages();
        last = g_messages->tail->previous;
        if (ImportTable.global.state->continuous_scroll_enabled && IS_SCROLLING_TYPE(type)) {
            InsertNode(g_messages, last, CreateMessage(text, type, duration));
        } else if (duration) {
            MeasureText(text, ImportTable.api.link->string_length(text), &size);
            if (size.x > g_window->screen_pix.size_x - 2 * BORDER)
                InsertList(g_messages, last, SplitMessage(text, type, duration));
            else
                InsertNode(g_messages, last, CreateMessage(text, type, duration));
        }
    } else {
        AppendMessage(text, type, duration);
    }
    if (!(g_window->window_flags & WINDOW_VISIBLE)) {
        ClearWindow();
        g_window->window_flags |= WINDOW_VISIBLE;
        ImportTable.api.link->app_window_set(g_window);
    }
    return g_messages->tail->previous;
}

// Original: WINMSG.DLL 0x20ae1670
// FUNCTION: WINMSG 0x20ae1670
void HideMessages(int type)
{
    ListNode* node = g_messages->head->next;
    ListNode* next;

    if (g_texts[type])
        ImportTable.api.link->memory_free((void**)&g_texts[type]);
    while (node != g_messages->tail) {
        if (((Message*)node->item)->type == type) {
            next = node->next;
            RemoveNode(g_messages, node, FreeMessage);
            node = next;
        } else {
            node = node->next;
        }
    }
}

// Original: WINMSG.DLL 0x20ae16e0
// FUNCTION: WINMSG 0x20ae16e0
void ClearMessages(void)
{
    ClearList(g_messages, FreeMessage);
}

// Original: WINMSG.DLL 0x20ae1700
// FUNCTION: WINMSG 0x20ae1700
int HasMessage(int type)
{
    ListNode* node;

    for (node = g_messages->head->next; node != g_messages->tail; node = node->next) {
        if (((Message*)node->item)->type == type)
            return TRUE;
    }
    return FALSE;
}

// Original: WINMSG.DLL 0x20ae1740
// FUNCTION: WINMSG 0x20ae1740
void HandleNotification(unsigned notification, unsigned data)
{
    switch (notification) {
    case NOTIFY_SHUTDOWN:
        CloseMessageWindow();
        break;
    case NOTIFY_FLIGHT_SAVE:
        SaveWindow((const FlightFile*)data);
        break;
    case NOTIFY_FLIGHT_LOAD:
        LoadWindow((const FlightFile*)data);
        break;
    }
}

// Original: WINMSG.DLL 0x20ae1780
// FUNCTION: WINMSG 0x20ae1780
void HandleFrame(unsigned value, unsigned data)
{
    Message* message = IsListEmpty(g_messages) ? NULL : (Message*)g_messages->head->next->item;

    if (g_window) {
        if (!message) {
            if ((g_window->window_flags & WINDOW_VISIBLE) && !(g_window->window_flags & WINDOW_UNDOCKED)) {
                g_window->window_flags &= ~WINDOW_VISIBLE;
                ImportTable.api.link->app_window_set(g_window);
            }
        } else {
            if (IS_SCROLLING_TYPE(message->type) && ImportTable.global.state->continuous_scroll_enabled)
                ScrollMessage();
            else
                DrawMessage();
            ImportTable.api.link->app_window_update(g_window);
        }
    }
}

// Original: WINMSG.DLL 0x20ae1830
// FUNCTION: WINMSG 0x20ae1830
void ClearWindow(void)
{
    ImportTable.api.link->memory_set(g_window->offscreen.image, (unsigned char)g_backgroundColor, g_window->offscreen.len);
}

// Moves the first message to the left. The rate of COM texts sets the speed.
// Original: WINMSG.DLL 0x20ae1860
// FUNCTION: WINMSG 0x20ae1860
void ScrollMessage(void)
{
    PIXRECT rect;
    int left;
    unsigned elapsed;
    Message* message = (Message*)g_messages->head->next->item;
    unsigned speed = (ImportTable.global.state->com_text_rate / 2 + 2) * 18; // Pixels per second

    if (message->redraw == TRUE) {
        message->redraw = FALSE;
        left = g_window->screen_pix.size_x;
    } else {
        elapsed = ImportTable.api.link->application_time_get() - message->startTime;
        left = g_window->screen_pix.size_x - speed * elapsed / 1000;
        if (message->position == left)
            return;
        if (message->position < -message->size.x) {
            ImportTable.events.link->post(CHAIN_NOTIFICATION, NOTIFY_MESSAGE_END, (unsigned)g_messages->head->next);
            RemoveFirstNode(g_messages, FreeMessage);
            return;
        }
    }
    message->position = left;
    rect.left = left + BORDER;
    rect.top = BORDER;
    rect.right = rect.left + message->size.x;
    rect.bottom = message->size.y + BORDER;
    ClearWindow();
    ImportTable.api.link->app_window_print_clip(g_window, &rect, g_textColors[message->type], -1, message->text, MESSAGE_FONT, 0);
}

// Draws the first message once and removes it when its time is over.
// Original: WINMSG.DLL 0x20ae1970
// FUNCTION: WINMSG 0x20ae1970
void DrawMessage(void)
{
    Message* message = (Message*)g_messages->head->next->item;

    if (message->duration < ImportTable.api.link->application_time_get() - message->startTime) {
        ImportTable.events.link->post(CHAIN_NOTIFICATION, NOTIFY_MESSAGE_END, (unsigned)g_messages->head->next);
        RemoveFirstNode(g_messages, FreeMessage);
    } else if (message->redraw == TRUE) {
        message->redraw = FALSE;
        ClearWindow();
        ImportTable.api.link->app_window_print(g_window, UPPER_LEFT_CORNER, g_textColors[message->type], message->text, 0);
    }
}

// Moves the position to the next space or to the end. Returns zero at the end.
// Original: WINMSG.DLL 0x20ae1a00
// FUNCTION: WINMSG 0x20ae1a00
int FindWordEnd(char* text, unsigned* position)
{
    unsigned i = *position;

    if (!text[i])
        return FALSE;
    while (text[i] && text[i] != ' ')
        ++i;
    *position = i;
    return TRUE;
}

// Original: WINMSG.DLL 0x20ae1a30
// FUNCTION: WINMSG 0x20ae1a30
ListNode* CreateMessage(char* text, int type, unsigned duration)
{
    Message* message;
    ListNode* node;
    char* copy;

    ImportTable.api.link->memory_alloc(1, sizeof(ListNode), (void**)&node, 1);
    ImportTable.api.link->memory_alloc(1, sizeof(Message), (void**)&message, 1);
    node->item = message;
    message->length = ImportTable.api.link->string_length(text);
    ImportTable.api.link->memory_alloc(1, message->length + 1, (void**)&copy, 1);
    message->text = copy;
    message->type = type;
    ImportTable.api.link->string_copy(message->text, text);
    MeasureText(text, message->length, &message->size);
    message->redraw = TRUE;
    message->startTime = ImportTable.api.link->application_time_get();
    if (IS_SCROLLING_TYPE(message->type)) {
        if (ImportTable.global.state->continuous_scroll_enabled == TRUE) {
            message->duration = 0;
            message->scrolling = TRUE;
        } else {
            message->duration = duration;
            message->scrolling = FALSE;
        }
    } else {
        message->duration = duration;
        message->scrolling = FALSE;
    }
    return node;
}

// Meant to create one message for each line that fits into the window and to divide the
// time between them. MeasureText ignores the length and measures the whole rest instead,
// so the text loses its first character, for an empty message, until the rest fits.
// The callers move the nodes but never free the list.
// Original: WINMSG.DLL 0x20ae1b80
// FUNCTION: WINMSG 0x20ae1b80
List* SplitMessage(char* text, int type, unsigned duration)
{
    PIXPOINT size = { 0, 0 };
    unsigned lineEnd = 0;
    unsigned position = 0;
    unsigned length = ImportTable.api.link->string_length(text);
    char* copy = ImportTable.api.link->string_duplicate(text);
    char* line = copy;
    List* list;

    ImportTable.api.link->memory_alloc(1, sizeof(List), (void**)&list, 0);
    CreateList(list);
    while (FindWordEnd(line, &position)) {
        MeasureText(line, position, &size);
        if (size.x > g_window->screen_pix.size_x - 2 * BORDER) {
            line[lineEnd] = '\0';
            InsertNode(list, list->tail->previous, CreateMessage(line, type, lineEnd * duration / length));
            line += lineEnd + 1;
            position = 0;
        } else {
            lineEnd = position;
            ++position;
        }
    }
    if (*line)
        InsertNode(list, list->tail->previous, CreateMessage(line, type, position * duration / length));
    ImportTable.api.link->memory_free((void**)&copy);
    return list;
}

// Adds a text to the collected text of its type, which starts with the shown text if
// there is one.
// Original: WINMSG.DLL 0x20ae1cb0
// FUNCTION: WINMSG 0x20ae1cb0
char* CollectText(char* shown, char* text, int type)
{
    char** collected = &g_texts[type];

    if (!shown) {
        if (!*collected) {
            *collected = ImportTable.api.link->string_duplicate(text);
        } else {
            ImportTable.api.link->memory_realloc(1, ImportTable.api.link->string_length(*collected) +
                ImportTable.api.link->string_length(text) + 1, (void**)collected);
            ImportTable.api.link->string_concatenate(*collected, text);
        }
    } else {
        if (*collected)
            ImportTable.api.link->memory_free((void**)collected);
        ImportTable.api.link->memory_alloc(1, ImportTable.api.link->string_length(shown) +
            ImportTable.api.link->string_length(text) + 1, (void**)collected, 0);
        ImportTable.api.link->string_copy(*collected, shown);
        ImportTable.api.link->string_concatenate(*collected, text);
    }
    return *collected;
}

// Adds a text to the last message of its type, or shows it behind all others.
// Original: WINMSG.DLL 0x20ae1d90
// FUNCTION: WINMSG 0x20ae1d90
void AppendMessage(char* text, int type, unsigned duration)
{
    PIXPOINT size;
    ListNode* node;
    ListNode* last;
    Message* message;
    unsigned length;
    char* fullText;

    for (node = g_messages->tail->previous; node != g_messages->head; node = node->previous) {
        if (((Message*)node->item)->type == type)
            break;
    }
    fullText = CollectText(node == g_messages->head ? NULL : ((Message*)node->item)->text, text, type);
    if (node == g_messages->head) {
        last = g_messages->tail->previous;
        if (ImportTable.global.state->continuous_scroll_enabled && IS_SCROLLING_TYPE(type)) {
            InsertNode(g_messages, last, CreateMessage(fullText, type, duration));
        } else if (duration) {
            MeasureText(fullText, ImportTable.api.link->string_length(fullText), &size);
            if (size.x > g_window->screen_pix.size_x - 2 * BORDER)
                InsertList(g_messages, last, SplitMessage(fullText, type, duration));
            else
                InsertNode(g_messages, last, CreateMessage(fullText, type, duration));
        }
    } else {
        length = ImportTable.api.link->string_length(text);
        message = (Message*)node->item;
        if (message->scrolling) {
            if (node == g_messages->head->next &&
                message->position + message->size.x <= g_window->screen_pix.size_x - 2 * BORDER) {
                // The end is already visible: continue with a message of its own.
                if (ImportTable.global.state->continuous_scroll_enabled && IS_SCROLLING_TYPE(type)) {
                    InsertNode(g_messages, node, CreateMessage(text, type, duration));
                } else if (duration) {
                    MeasureText(text, ImportTable.api.link->string_length(text), &size);
                    if (size.x > g_window->screen_pix.size_x - 2 * BORDER)
                        InsertList(g_messages, node, SplitMessage(text, type, duration));
                    else
                        InsertNode(g_messages, node, CreateMessage(text, type, duration));
                }
            } else {
                // The size still is that of the old text.
                ImportTable.api.link->memory_free((void**)&message->text);
                message->text = ImportTable.api.link->string_duplicate(fullText);
                message->length += length;
            }
        } else {
            last = node->previous;
            duration += message->duration;
            RemoveNode(g_messages, node, FreeMessage);
            if (ImportTable.global.state->continuous_scroll_enabled && IS_SCROLLING_TYPE(type)) {
                InsertNode(g_messages, last, CreateMessage(fullText, type, duration));
            } else if (duration) {
                MeasureText(fullText, ImportTable.api.link->string_length(fullText), &size);
                if (size.x > g_window->screen_pix.size_x - 2 * BORDER)
                    InsertList(g_messages, last, SplitMessage(fullText, type, duration));
                else
                    InsertNode(g_messages, last, CreateMessage(fullText, type, duration));
            }
        }
    }
}

// Original: WINMSG.DLL 0x20ae20b0
// FUNCTION: WINMSG 0x20ae20b0
void FreeMessage(ListNode* node)
{
    ImportTable.api.link->memory_free((void**)&((Message*)node->item)->text);
    ImportTable.api.link->memory_free(&node->item);
}

// Original: WINMSG.DLL 0x20ae20e0
// FUNCTION: WINMSG 0x20ae20e0
void SaveWindow(const FlightFile* file)
{
    ImportTable.flights.link->saveVariables("MessageWindow", g_windowVariables, g_window, file);
}

// Original: WINMSG.DLL 0x20ae2110
// FUNCTION: WINMSG 0x20ae2110
void LoadWindow(const FlightFile* file)
{
    ImportTable.flights.link->loadVariables("MessageWindow", g_windowVariables, g_window, file);
    ImportTable.api.link->app_window_set(g_window);
}
