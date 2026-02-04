/*
 * ASCII-OS: A TempleOS-inspired 32-bit UEFI Application
 * 
 * This is a single-file UEFI application that provides a text-based
 * operating system environment using only UEFI boot services.
 */

#include <efi.h>
#include <efilib.h>

/* Global UEFI system table and boot services */
EFI_SYSTEM_TABLE *ST;
EFI_BOOT_SERVICES *BS;
EFI_SIMPLE_TEXT_INPUT_PROTOCOL *ConIn;
EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *ConOut;

/* Mouse support via Simple Pointer Protocol */
EFI_SIMPLE_POINTER_PROTOCOL *Mouse = NULL;
BOOLEAN mouse_available = FALSE;

/* Screen dimensions (typical UEFI console) */
#define SCREEN_WIDTH 80
#define SCREEN_HEIGHT 25

/* Color attributes for text */
#define COLOR_NORMAL    EFI_TEXT_ATTR(EFI_LIGHTGRAY, EFI_BLACK)
#define COLOR_TOPBAR    EFI_TEXT_ATTR(EFI_BLACK, EFI_LIGHTGRAY)
#define COLOR_HIGHLIGHT EFI_TEXT_ATTR(EFI_YELLOW, EFI_BLACK)
#define COLOR_WINDOW    EFI_TEXT_ATTR(EFI_WHITE, EFI_BLUE)

/* Cursor position for mouse/overlay */
typedef struct {
    INTN x;  /* Changed to INTN to support negative values during calculation */
    INTN y;
} Cursor;

Cursor cursor = {40, 12};

/* Mouse state */
typedef struct {
    INTN x;
    INTN y;
    BOOLEAN left_button;
    BOOLEAN right_button;
} MouseState;

MouseState mouse_state = {40, 12, FALSE, FALSE};

/* Window structure for movable windows */
typedef struct {
    INTN x;
    INTN y;
    UINTN width;
    UINTN height;
    CHAR16 title[64];
    BOOLEAN is_dragging;
    INTN drag_offset_x;
    INTN drag_offset_y;
    BOOLEAN active;
} Window;

/* Global window for current app */
Window current_window;

/* Buffer for notepad and editor */
#define MAX_LINES 100
#define MAX_LINE_LENGTH 256
CHAR16 notepad_buffer[MAX_LINES][MAX_LINE_LENGTH];
UINTN notepad_lines = 0;
UINTN notepad_cursor_line = 0;
UINTN notepad_cursor_col = 0;

/* Simple math expression evaluator */
INTN evaluate_expression(CHAR16 *expr) {
    INTN result = 0;
    INTN current_num = 0;
    CHAR16 op = L'+';
    UINTN i = 0;
    
    while (expr[i] != 0) {
        if (expr[i] >= L'0' && expr[i] <= L'9') {
            current_num = current_num * 10 + (expr[i] - L'0');
        } else if (expr[i] == L'+' || expr[i] == L'-' || 
                   expr[i] == L'*' || expr[i] == L'/') {
            /* Apply previous operation */
            if (op == L'+') result += current_num;
            else if (op == L'-') result -= current_num;
            else if (op == L'*') result *= current_num;
            else if (op == L'/' && current_num != 0) result /= current_num;
            
            op = expr[i];
            current_num = 0;
        }
        i++;
    }
    
    /* Apply final operation */
    if (op == L'+') result += current_num;
    else if (op == L'-') result -= current_num;
    else if (op == L'*') result *= current_num;
    else if (op == L'/' && current_num != 0) result /= current_num;
    
    return result;
}

/* Draw desktop wallpaper/background with pattern */
VOID draw_desktop(VOID) {
    ConOut->SetAttribute(ConOut, EFI_TEXT_ATTR(EFI_DARKGRAY, EFI_BLACK));
    
    /* Draw subtle pattern on desktop */
    for (UINTN y = 1; y < SCREEN_HEIGHT - 1; y++) {
        set_cursor(0, y);
        for (UINTN x = 0; x < SCREEN_WIDTH; x++) {
            /* Create a subtle diagonal pattern */
            if ((x + y) % 4 == 0) {
                ConOut->OutputString(ConOut, L"\u2591");  /* Light shade */
            } else {
                ConOut->OutputString(ConOut, L" ");
            }
        }
    }
}

/* Clear screen and reset attributes */
VOID clear_screen(VOID) {
    ConOut->ClearScreen(ConOut);
    ConOut->SetAttribute(ConOut, COLOR_NORMAL);
}

/* Set cursor position */
VOID set_cursor(UINTN x, UINTN y) {
    ConOut->SetCursorPosition(ConOut, x, y);
}

/* Draw modern GNOME-like top bar */
VOID draw_topbar(VOID) {
    EFI_TIME time;
    CHAR16 buf[100];
    
    /* Get current time from UEFI runtime services */
    ST->RuntimeServices->GetTime(&time, NULL);
    
    /* Modern dark theme */
    ConOut->SetAttribute(ConOut, EFI_TEXT_ATTR(EFI_WHITE, EFI_BLACK));
    set_cursor(0, 0);
    
    /* Clear the line with dark background */
    for (UINTN i = 0; i < SCREEN_WIDTH; i++) {
        ConOut->OutputString(ConOut, L" ");
    }
    
    /* GNOME-style Activities button on left */
    set_cursor(1, 0);
    ConOut->SetAttribute(ConOut, EFI_TEXT_ATTR(EFI_WHITE, EFI_BLACK));
    ConOut->OutputString(ConOut, L"\u25a0 Activities");  /* Square icon like GNOME */
    
    /* Center menu items */
    set_cursor(28, 0);
    ConOut->SetAttribute(ConOut, EFI_TEXT_ATTR(EFI_LIGHTGRAY, EFI_BLACK));
    ConOut->OutputString(ConOut, L"ASCII-OS");
    
    /* Right side - system icons and clock */
    set_cursor(60, 0);
    ConOut->SetAttribute(ConOut, EFI_TEXT_ATTR(EFI_LIGHTGRAY, EFI_BLACK));
    
    /* Volume icon */
    ConOut->OutputString(ConOut, L"\u266b ");
    
    /* Network icon (WiFi symbol) */
    ConOut->OutputString(ConOut, L"\u263c ");
    
    /* Clock with modern format */
    SPrint(buf, sizeof(buf), L"%02d:%02d", time.Hour, time.Minute);
    ConOut->OutputString(ConOut, buf);
    
    /* Power icon */
    ConOut->OutputString(ConOut, L" \u26a1");
    
    ConOut->SetAttribute(ConOut, COLOR_NORMAL);
}

/* Draw GNOME-like dock/app launcher at bottom */
VOID draw_dock(VOID) {
    /* Draw app icons in a dock-like layout */
    ConOut->SetAttribute(ConOut, EFI_TEXT_ATTR(EFI_WHITE, EFI_DARKGRAY));
    
    set_cursor(0, 24);
    /* Fill entire bottom line with dark background */
    for (UINTN i = 0; i < SCREEN_WIDTH; i++) {
        ConOut->OutputString(ConOut, L" ");
    }
    
    /* Draw centered app icons with separators */
    set_cursor(15, 24);
    ConOut->SetAttribute(ConOut, EFI_TEXT_ATTR(EFI_YELLOW, EFI_DARKGRAY));
    ConOut->OutputString(ConOut, L"\u270e");  /* Pencil for Notepad */
    
    ConOut->SetAttribute(ConOut, EFI_TEXT_ATTR(EFI_WHITE, EFI_DARKGRAY));
    ConOut->OutputString(ConOut, L" | ");
    
    ConOut->SetAttribute(ConOut, EFI_TEXT_ATTR(EFI_CYAN, EFI_DARKGRAY));
    ConOut->OutputString(ConOut, L"\u2211");  /* Sigma for Calculator */
    
    ConOut->SetAttribute(ConOut, EFI_TEXT_ATTR(EFI_WHITE, EFI_DARKGRAY));
    ConOut->OutputString(ConOut, L" | ");
    
    ConOut->SetAttribute(ConOut, EFI_TEXT_ATTR(EFI_GREEN, EFI_DARKGRAY));
    ConOut->OutputString(ConOut, L"\u2630");  /* Menu for Editor */
    
    ConOut->SetAttribute(ConOut, EFI_TEXT_ATTR(EFI_WHITE, EFI_DARKGRAY));
    ConOut->OutputString(ConOut, L" | ");
    
    ConOut->SetAttribute(ConOut, EFI_TEXT_ATTR(EFI_MAGENTA, EFI_DARKGRAY));
    ConOut->OutputString(ConOut, L"\u25cf");  /* Dot for Donut */
    
    ConOut->SetAttribute(ConOut, EFI_TEXT_ATTR(EFI_WHITE, EFI_DARKGRAY));
    ConOut->OutputString(ConOut, L" | ");
    
    ConOut->SetAttribute(ConOut, EFI_TEXT_ATTR(EFI_LIGHTRED, EFI_DARKGRAY));
    ConOut->OutputString(ConOut, L"\u26d4");  /* No entry for Quit */
    
    /* Show app grid button on far left */
    set_cursor(2, 24);
    ConOut->SetAttribute(ConOut, EFI_TEXT_ATTR(EFI_WHITE, EFI_DARKGRAY));
    ConOut->OutputString(ConOut, L"\u25a6\u25a6");  /* Grid icon */
    
    /* Hint text on right */
    set_cursor(50, 24);
    ConOut->SetAttribute(ConOut, EFI_TEXT_ATTR(EFI_LIGHTGRAY, EFI_DARKGRAY));
    ConOut->OutputString(ConOut, L"Use mouse to click");
    
    ConOut->SetAttribute(ConOut, COLOR_NORMAL);
}

/* Initialize a window */
VOID init_window(Window *win, INTN x, INTN y, UINTN width, UINTN height, CHAR16 *title) {
    win->x = x;
    win->y = y;
    win->width = width;
    win->height = height;
    StrCpy(win->title, title);
    win->is_dragging = FALSE;
    win->drag_offset_x = 0;
    win->drag_offset_y = 0;
    win->active = TRUE;
}

/* Check if cursor is in window title bar (for dragging) */
BOOLEAN cursor_in_titlebar(Window *win) {
    return (cursor.x >= win->x && cursor.x < win->x + (INTN)win->width &&
            cursor.y == win->y);
}

/* Handle window dragging */
VOID handle_window_drag(Window *win, BOOLEAN left_button_down, BOOLEAN was_button_down) {
    /* Start dragging */
    if (left_button_down && !was_button_down && cursor_in_titlebar(win)) {
        win->is_dragging = TRUE;
        win->drag_offset_x = cursor.x - win->x;
        win->drag_offset_y = cursor.y - win->y;
    }
    
    /* Stop dragging */
    if (!left_button_down && was_button_down) {
        win->is_dragging = FALSE;
    }
    
    /* Update window position while dragging */
    if (win->is_dragging && left_button_down) {
        win->x = cursor.x - win->drag_offset_x;
        win->y = cursor.y - win->drag_offset_y;
        
        /* Clamp window to screen bounds */
        if (win->x < 0) win->x = 0;
        if (win->y < 1) win->y = 1;  /* Keep below top bar */
        if (win->x + (INTN)win->width > (INTN)SCREEN_WIDTH) {
            win->x = SCREEN_WIDTH - win->width;
        }
        if (win->y + (INTN)win->height > (INTN)(SCREEN_HEIGHT - 1)) {
            win->y = SCREEN_HEIGHT - 1 - win->height;
        }
    }
}

/* Draw a modern window frame with shadow effect */
VOID draw_window(Window *win) {
    UINTN x = win->x;
    UINTN y = win->y;
    UINTN width = win->width;
    UINTN height = win->height;
    CHAR16 *title = win->title;
    
    /* Draw shadow first (offset by 1) */
    ConOut->SetAttribute(ConOut, EFI_TEXT_ATTR(EFI_DARKGRAY, EFI_BLACK));
    for (UINTN i = 1; i <= height; i++) {
        if (y + i < SCREEN_HEIGHT && x + width < SCREEN_WIDTH) {
            set_cursor(x + width, y + i);
            ConOut->OutputString(ConOut, L"\u2592");  /* Medium shade for shadow */
        }
    }
    if (y + height < SCREEN_HEIGHT) {
        set_cursor(x + 1, y + height);
        for (UINTN i = 1; i < width && x + i < SCREEN_WIDTH; i++) {
            ConOut->OutputString(ConOut, L"\u2592");
        }
    }
    
    /* Main window with modern flat design */
    ConOut->SetAttribute(ConOut, EFI_TEXT_ATTR(EFI_WHITE, EFI_BLUE));
    
    /* Top border - flat style */
    set_cursor(x, y);
    ConOut->OutputString(ConOut, L"\u2554");  /* Double line top-left */
    for (UINTN i = 0; i < width - 2; i++) {
        ConOut->OutputString(ConOut, L"\u2550");  /* Double horizontal line */
    }
    ConOut->OutputString(ConOut, L"\u2557");  /* Double line top-right */
    
    /* Title bar with modern styling */
    if (title) {
        set_cursor(x + 2, y);
        ConOut->SetAttribute(ConOut, win->is_dragging ? 
            EFI_TEXT_ATTR(EFI_WHITE, EFI_BLUE) : 
            EFI_TEXT_ATTR(EFI_YELLOW, EFI_BLUE));
        ConOut->OutputString(ConOut, title);
        
        /* Show drag indicator when dragging */
        if (win->is_dragging) {
            set_cursor(x + StrLen(title) + 3, y);
            ConOut->SetAttribute(ConOut, EFI_TEXT_ATTR(EFI_LIGHTGRAY, EFI_BLUE));
            ConOut->OutputString(ConOut, L"\u21c4");  /* Left-right arrow */
        }
        
        /* Window control buttons (minimize, maximize, close) */
        if (x + width >= 8) {
            set_cursor(x + width - 8, y);
            ConOut->SetAttribute(ConOut, EFI_TEXT_ATTR(EFI_LIGHTGRAY, EFI_BLUE));
            ConOut->OutputString(ConOut, L"\u25cb \u25a1 \u2715");  /* Circle, Square, X */
        }
    }
    
    ConOut->SetAttribute(ConOut, EFI_TEXT_ATTR(EFI_WHITE, EFI_BLUE));
    
    /* Sides with double lines */
    for (UINTN i = 1; i < height - 1; i++) {
        if (y + i < SCREEN_HEIGHT - 1) {
            set_cursor(x, y + i);
            ConOut->OutputString(ConOut, L"\u2551");  /* Double vertical line */
            if (x + width - 1 < SCREEN_WIDTH) {
                set_cursor(x + width - 1, y + i);
                ConOut->OutputString(ConOut, L"\u2551");
            }
        }
    }
    
    /* Bottom border */
    if (y + height - 1 < SCREEN_HEIGHT - 1) {
        set_cursor(x, y + height - 1);
        ConOut->OutputString(ConOut, L"\u255a");  /* Double line bottom-left */
        for (UINTN i = 0; i < width - 2; i++) {
            ConOut->OutputString(ConOut, L"\u2550");
        }
        ConOut->OutputString(ConOut, L"\u255d");  /* Double line bottom-right */
    }
    
    ConOut->SetAttribute(ConOut, COLOR_NORMAL);
}

/* Read a single keystroke with waiting */
EFI_INPUT_KEY read_key(VOID) {
    EFI_INPUT_KEY key;
    UINTN index;
    
    /* Wait for key event */
    BS->WaitForEvent(1, &ConIn->WaitForKey, &index);
    
    /* Read the keystroke */
    ConIn->ReadKeyStroke(ConIn, &key);
    
    return key;
}

/* Initialize mouse support if available */
VOID init_mouse(VOID) {
    EFI_STATUS status;
    EFI_GUID pointer_guid = EFI_SIMPLE_POINTER_PROTOCOL_GUID;
    
    /* Try to locate Simple Pointer Protocol for mouse */
    status = BS->LocateProtocol(&pointer_guid, NULL, (VOID **)&Mouse);
    
    if (!EFI_ERROR(status) && Mouse != NULL) {
        mouse_available = TRUE;
        /* Reset the mouse */
        Mouse->Reset(Mouse, FALSE);
        Print(L"Mouse detected and initialized!\r\n");
        BS->Stall(1000000);  /* Show message for 1 second */
    } else {
        mouse_available = FALSE;
        Print(L"No mouse detected - using keyboard arrow keys for cursor\r\n");
        BS->Stall(1000000);
    }
}

/* Poll mouse and update cursor position */
VOID poll_mouse(VOID) {
    if (!mouse_available || Mouse == NULL) {
        return;
    }
    
    EFI_SIMPLE_POINTER_STATE state;
    EFI_STATUS status;
    
    /* Check if there's mouse movement */
    status = BS->CheckEvent(Mouse->WaitForInput);
    if (EFI_ERROR(status)) {
        return;  /* No mouse event */
    }
    
    /* Read mouse state */
    status = Mouse->GetState(Mouse, &state);
    if (EFI_ERROR(status)) {
        return;
    }
    
    /* Update mouse position (scale movement) */
    /* RelativeMovementX/Y are in mickeys, scale them down */
    mouse_state.x += state.RelativeMovementX / 10000;
    mouse_state.y += state.RelativeMovementY / 10000;
    
    /* Clamp to screen boundaries */
    if (mouse_state.x < 0) mouse_state.x = 0;
    if (mouse_state.x >= (INTN)SCREEN_WIDTH) mouse_state.x = SCREEN_WIDTH - 1;
    if (mouse_state.y < 1) mouse_state.y = 1;  /* Don't go into top bar */
    if (mouse_state.y >= (INTN)(SCREEN_HEIGHT - 1)) mouse_state.y = SCREEN_HEIGHT - 2;
    
    /* Update cursor position */
    cursor.x = mouse_state.x;
    cursor.y = mouse_state.y;
    
    /* Update button states */
    mouse_state.left_button = state.LeftButton;
    mouse_state.right_button = state.RightButton;
}

/* Check if cursor is within a rectangular area (for click detection) */
BOOLEAN cursor_in_area(UINTN x, UINTN y, UINTN width, UINTN height) {
    return (cursor.x >= (INTN)x && cursor.x < (INTN)(x + width) &&
            cursor.y >= (INTN)y && cursor.y < (INTN)(y + height));
}

/* Save buffer to file using UEFI Simple File System Protocol */
EFI_STATUS save_to_file(CHAR16 *filename, CHAR16 buffer[MAX_LINES][MAX_LINE_LENGTH], UINTN num_lines) {
    EFI_STATUS status;
    EFI_GUID fs_guid = EFI_SIMPLE_FILE_SYSTEM_PROTOCOL_GUID;
    EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *fs;
    EFI_FILE_PROTOCOL *root;
    EFI_FILE_PROTOCOL *file;
    UINTN handles_count = 0;
    EFI_HANDLE *handles = NULL;
    
    /* Locate filesystem protocol - try to find writable filesystem */
    status = BS->LocateHandleBuffer(ByProtocol, &fs_guid, NULL, &handles_count, &handles);
    if (EFI_ERROR(status) || handles_count == 0) {
        /* No filesystem available */
        return EFI_NOT_FOUND;
    }
    
    /* Open the first available filesystem */
    status = BS->HandleProtocol(handles[0], &fs_guid, (VOID **)&fs);
    BS->FreePool(handles);
    
    if (EFI_ERROR(status)) {
        return status;
    }
    
    /* Open the root directory */
    status = fs->OpenVolume(fs, &root);
    if (EFI_ERROR(status)) {
        return status;
    }
    
    /* Create/open the file for writing */
    status = root->Open(root, &file, filename, 
                       EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE | EFI_FILE_MODE_CREATE,
                       0);
    
    if (EFI_ERROR(status)) {
        root->Close(root);
        return status;
    }
    
    /* Write each line to the file */
    for (UINTN i = 0; i < num_lines; i++) {
        UINTN len = StrLen(buffer[i]) * sizeof(CHAR16);
        file->Write(file, &len, buffer[i]);
        
        /* Add newline */
        CHAR16 newline[] = L"\r\n";
        len = 4;
        file->Write(file, &len, newline);
    }
    
    file->Close(file);
    root->Close(root);
    
    return EFI_SUCCESS;
}

/* Load file from UEFI filesystem */
EFI_STATUS load_from_file(CHAR16 *filename, CHAR16 buffer[MAX_LINES][MAX_LINE_LENGTH], UINTN *num_lines) {
    EFI_STATUS status;
    EFI_GUID fs_guid = EFI_SIMPLE_FILE_SYSTEM_PROTOCOL_GUID;
    EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *fs;
    EFI_FILE_PROTOCOL *root;
    EFI_FILE_PROTOCOL *file;
    UINTN handles_count = 0;
    EFI_HANDLE *handles = NULL;
    CHAR16 *file_buffer;
    UINTN file_size = 8192;  /* Read up to 8KB */
    
    *num_lines = 0;
    
    /* Locate filesystem protocol */
    status = BS->LocateHandleBuffer(ByProtocol, &fs_guid, NULL, &handles_count, &handles);
    if (EFI_ERROR(status) || handles_count == 0) {
        return EFI_NOT_FOUND;
    }
    
    status = BS->HandleProtocol(handles[0], &fs_guid, (VOID **)&fs);
    BS->FreePool(handles);
    
    if (EFI_ERROR(status)) return status;
    
    status = fs->OpenVolume(fs, &root);
    if (EFI_ERROR(status)) return status;
    
    /* Open file for reading */
    status = root->Open(root, &file, filename, EFI_FILE_MODE_READ, 0);
    if (EFI_ERROR(status)) {
        root->Close(root);
        return status;
    }
    
    /* Allocate buffer for file contents */
    status = BS->AllocatePool(EfiLoaderData, file_size, (VOID **)&file_buffer);
    if (EFI_ERROR(status)) {
        file->Close(file);
        root->Close(root);
        return status;
    }
    
    /* Read file */
    status = file->Read(file, &file_size, file_buffer);
    file->Close(file);
    root->Close(root);
    
    if (EFI_ERROR(status)) {
        BS->FreePool(file_buffer);
        return status;
    }
    
    /* Parse into lines */
    UINTN line = 0;
    UINTN col = 0;
    for (UINTN i = 0; i < file_size / sizeof(CHAR16) && line < MAX_LINES; i++) {
        if (file_buffer[i] == L'\r' || file_buffer[i] == L'\n') {
            buffer[line][col] = 0;
            if (col > 0) line++;
            col = 0;
        } else if (col < MAX_LINE_LENGTH - 1) {
            buffer[line][col++] = file_buffer[i];
        }
    }
    
    if (col > 0) {
        buffer[line][col] = 0;
        line++;
    }
    
    *num_lines = line;
    BS->FreePool(file_buffer);
    
    return EFI_SUCCESS;
}

/* Notepad application */
VOID app_notepad(VOID) {
    EFI_INPUT_KEY key;
    BOOLEAN running = TRUE;
    BOOLEAN was_left_button = FALSE;
    
    /* Initialize window */
    init_window(&current_window, 10, 3, 60, 18, L" Notepad ");
    
    notepad_cursor_line = 0;
    notepad_cursor_col = 0;
    
    while (running) {
        clear_screen();
        draw_desktop();  /* Draw wallpaper */
        draw_topbar();
        draw_dock();
        
        /* Draw window at current position */
        draw_window(&current_window);
        
        /* Display current buffer inside window */
        ConOut->SetAttribute(ConOut, EFI_TEXT_ATTR(EFI_WHITE, EFI_BLUE));
        for (UINTN i = 0; i < 16 && i < notepad_lines; i++) {
            if (current_window.y + 1 + i < SCREEN_HEIGHT - 1) {
                set_cursor(current_window.x + 2, current_window.y + 1 + i);
                /* Clear line inside window */
                for (UINTN j = 0; j < current_window.width - 4; j++) {
                    ConOut->OutputString(ConOut, L" ");
                }
                set_cursor(current_window.x + 2, current_window.y + 1 + i);
                
                /* Display text (truncate to window width) */
                CHAR16 line_buf[MAX_LINE_LENGTH];
                StrCpy(line_buf, notepad_buffer[i]);
                if (StrLen(line_buf) > current_window.width - 4) {
                    line_buf[current_window.width - 4] = 0;
                }
                ConOut->OutputString(ConOut, line_buf);
            }
        }
        
        /* Show hint text below window */
        ConOut->SetAttribute(ConOut, EFI_TEXT_ATTR(EFI_LIGHTGRAY, EFI_BLACK));
        if (current_window.y + current_window.height < SCREEN_HEIGHT - 1) {
            set_cursor(current_window.x, current_window.y + current_window.height);
            ConOut->OutputString(ConOut, L"Type text. F2=Save, ESC=Exit. Drag titlebar to move");
        }
        
        /* Show text cursor if not dragging */
        if (!current_window.is_dragging && 
            notepad_cursor_line < 16 &&
            current_window.y + 1 + notepad_cursor_line < SCREEN_HEIGHT - 1 &&
            current_window.x + 2 + notepad_cursor_col < SCREEN_WIDTH) {
            ConOut->SetAttribute(ConOut, EFI_TEXT_ATTR(EFI_BLACK, EFI_LIGHTGRAY));
            set_cursor(current_window.x + 2 + notepad_cursor_col, 
                      current_window.y + 1 + notepad_cursor_line);
            ConOut->OutputString(ConOut, L" ");
        }
        
        /* Draw mouse cursor */
        set_cursor(cursor.x, cursor.y);
        ConOut->SetAttribute(ConOut, EFI_TEXT_ATTR(EFI_WHITE, EFI_BLACK));
        ConOut->OutputString(ConOut, mouse_available ? L"\u25b6" : L"+");
        ConOut->SetAttribute(ConOut, COLOR_NORMAL);
        
        /* Poll mouse for dragging */
        if (mouse_available) {
            poll_mouse();
            handle_window_drag(&current_window, mouse_state.left_button, was_left_button);
            was_left_button = mouse_state.left_button;
        }
        
        /* Check for keyboard input (non-blocking) */
        EFI_STATUS status = BS->CheckEvent(ConIn->WaitForKey);
        if (!EFI_ERROR(status)) {
            ConIn->ReadKeyStroke(ConIn, &key);
            
            if (key.ScanCode == SCAN_ESC) {
                running = FALSE;
            } else if (key.ScanCode == SCAN_F2) {
                /* Save to file */
                EFI_STATUS save_status = save_to_file(L"\\notepad.txt", notepad_buffer, notepad_lines);
                /* Show save status briefly */
                ConOut->SetAttribute(ConOut, EFI_TEXT_ATTR(EFI_YELLOW, EFI_BLACK));
                set_cursor(current_window.x, current_window.y + current_window.height);
                if (EFI_ERROR(save_status)) {
                    ConOut->OutputString(ConOut, L"Save failed (filesystem unavailable)");
                } else {
                    ConOut->OutputString(ConOut, L"Saved to \\notepad.txt successfully!");
                }
                BS->Stall(1000000);  /* Show for 1 second */
            } else if (key.UnicodeChar == CHAR_BACKSPACE) {
                if (notepad_cursor_col > 0) {
                    notepad_cursor_col--;
                    notepad_buffer[notepad_cursor_line][notepad_cursor_col] = 0;
                }
            } else if (key.UnicodeChar == CHAR_CARRIAGE_RETURN) {
                notepad_buffer[notepad_cursor_line][notepad_cursor_col] = 0;
                notepad_cursor_line++;
                notepad_cursor_col = 0;
                if (notepad_cursor_line >= MAX_LINES) notepad_cursor_line = MAX_LINES - 1;
                if (notepad_cursor_line >= notepad_lines) notepad_lines = notepad_cursor_line + 1;
            } else if (key.UnicodeChar >= 32 && key.UnicodeChar < 127) {
                if (notepad_cursor_col < MAX_LINE_LENGTH - 1 && 
                    notepad_cursor_col < current_window.width - 5) {
                    notepad_buffer[notepad_cursor_line][notepad_cursor_col++] = key.UnicodeChar;
                    notepad_buffer[notepad_cursor_line][notepad_cursor_col] = 0;
                    if (notepad_cursor_line >= notepad_lines) notepad_lines = notepad_cursor_line + 1;
                }
            }
        }
        
        BS->Stall(50000);  /* 50ms delay */
    }
}

/* Calculator application */
VOID app_calc(VOID) {
    EFI_INPUT_KEY key;
    BOOLEAN running = TRUE;
    CHAR16 input[128];
    UINTN input_pos = 0;
    CHAR16 result_str[64];
    
    input[0] = 0;
    
    clear_screen();
    draw_topbar();
    draw_window(15, 6, 50, 12, L" Calculator ");
    
    set_cursor(17, 8);
    ConOut->OutputString(ConOut, L"Enter expression (e.g., 5+3*2):");
    
    set_cursor(17, 15);
    ConOut->OutputString(ConOut, L"ENTER=Calculate, ESC=Exit");
    
    while (running) {
        /* Display input */
        set_cursor(17, 10);
        ConOut->OutputString(ConOut, L"                                              ");
        set_cursor(17, 10);
        ConOut->OutputString(ConOut, input);
        
        key = read_key();
        
        if (key.ScanCode == SCAN_ESC) {
            running = FALSE;
        } else if (key.UnicodeChar == CHAR_CARRIAGE_RETURN) {
            /* Evaluate expression */
            INTN result = evaluate_expression(input);
            SPrint(result_str, sizeof(result_str), L"Result: %d", result);
            
            set_cursor(17, 12);
            ConOut->OutputString(ConOut, L"                                              ");
            set_cursor(17, 12);
            ConOut->OutputString(ConOut, result_str);
            
            /* Clear input */
            input[0] = 0;
            input_pos = 0;
        } else if (key.UnicodeChar == CHAR_BACKSPACE) {
            if (input_pos > 0) {
                input_pos--;
                input[input_pos] = 0;
            }
        } else if ((key.UnicodeChar >= L'0' && key.UnicodeChar <= L'9') ||
                   key.UnicodeChar == L'+' || key.UnicodeChar == L'-' ||
                   key.UnicodeChar == L'*' || key.UnicodeChar == L'/') {
            if (input_pos < 127) {
                input[input_pos++] = key.UnicodeChar;
                input[input_pos] = 0;
            }
        }
    }
}

/* Editor application */
VOID app_editor(VOID) {
    EFI_INPUT_KEY key;
    BOOLEAN running = TRUE;
    CHAR16 editor_buffer[MAX_LINES][MAX_LINE_LENGTH];
    UINTN editor_lines = 1;
    UINTN editor_cursor_line = 0;
    UINTN editor_cursor_col = 0;
    
    /* Try to load sample.txt */
    EFI_STATUS status = load_from_file(L"\\sample.txt", editor_buffer, &editor_lines);
    
    if (EFI_ERROR(status)) {
        /* Create default content */
        StrCpy(editor_buffer[0], L"This is a sample file.");
        StrCpy(editor_buffer[1], L"Edit this text and press F2 to save.");
        editor_lines = 2;
    }
    
    clear_screen();
    draw_topbar();
    draw_window(8, 2, 64, 20, L" Editor - sample.txt ");
    
    set_cursor(10, 21);
    ConOut->OutputString(ConOut, L"F2=Save, F3=Reload, ESC=Exit");
    
    while (running) {
        /* Display buffer */
        for (UINTN i = 0; i < 18 && i < editor_lines; i++) {
            set_cursor(10, 3 + i);
            ConOut->OutputString(ConOut, L"                                                            ");
            set_cursor(10, 3 + i);
            ConOut->OutputString(ConOut, editor_buffer[i]);
        }
        
        /* Show cursor */
        set_cursor(10 + editor_cursor_col, 3 + editor_cursor_line);
        
        key = read_key();
        
        if (key.ScanCode == SCAN_ESC) {
            running = FALSE;
        } else if (key.ScanCode == SCAN_F2) {
            /* Save file */
            status = save_to_file(L"\\sample.txt", editor_buffer, editor_lines);
            set_cursor(10, 21);
            if (EFI_ERROR(status)) {
                ConOut->OutputString(ConOut, L"Save failed (filesystem unavailable)");
            } else {
                ConOut->OutputString(ConOut, L"Saved to \\sample.txt            ");
            }
        } else if (key.ScanCode == SCAN_F3) {
            /* Reload file */
            load_from_file(L"\\sample.txt", editor_buffer, &editor_lines);
            editor_cursor_line = 0;
            editor_cursor_col = 0;
        } else if (key.UnicodeChar == CHAR_BACKSPACE) {
            if (editor_cursor_col > 0) {
                editor_cursor_col--;
                editor_buffer[editor_cursor_line][editor_cursor_col] = 0;
            }
        } else if (key.UnicodeChar == CHAR_CARRIAGE_RETURN) {
            editor_buffer[editor_cursor_line][editor_cursor_col] = 0;
            editor_cursor_line++;
            editor_cursor_col = 0;
            if (editor_cursor_line >= MAX_LINES) editor_cursor_line = MAX_LINES - 1;
            if (editor_cursor_line >= editor_lines) editor_lines = editor_cursor_line + 1;
        } else if (key.UnicodeChar >= 32 && key.UnicodeChar < 127) {
            if (editor_cursor_col < MAX_LINE_LENGTH - 1) {
                editor_buffer[editor_cursor_line][editor_cursor_col++] = key.UnicodeChar;
                editor_buffer[editor_cursor_line][editor_cursor_col] = 0;
                if (editor_cursor_line >= editor_lines) editor_lines = editor_cursor_line + 1;
            }
        }
    }
}

/* Rotating ASCII donut animation */
VOID app_donut(VOID) {
    EFI_INPUT_KEY key;
    CHAR16 output[1760];
    float A = 0, B = 0;
    float z[1760];
    UINTN event_index;
    
    clear_screen();
    draw_topbar();
    draw_window(5, 2, 70, 21, L" Donut Animation ");
    
    set_cursor(7, 22);
    ConOut->OutputString(ConOut, L"Press ESC to exit");
    
    while (TRUE) {
        /* Check for ESC key without blocking */
        EFI_STATUS status = BS->CheckEvent(ConIn->WaitForKey);
        if (!EFI_ERROR(status)) {
            ConIn->ReadKeyStroke(ConIn, &key);
            if (key.ScanCode == SCAN_ESC) {
                break;
            }
        }
        
        /* Clear buffers */
        for (UINTN i = 0; i < 1760; i++) {
            output[i] = L' ';
            z[i] = 0;
        }
        
        /* Render donut */
        for (float j = 0; j < 6.28f; j += 0.07f) {
            for (float i = 0; i < 6.28f; i += 0.02f) {
                float c = ((float)((int)(1000 * (float)((int)(1000 * (float)((int)(1000.0f * 3.14159265f / 180.0f * 57.29578f)))))) / 1000.0f / 1000.0f / 1000.0f;
                float d = ((float)((int)(1000 * (float)((int)(1000 * (float)((int)(1000.0f * 3.14159265f / 180.0f * 57.29578f)))))) / 1000.0f / 1000.0f / 1000.0f;
                float e = ((float)((int)(1000 * (float)((int)(1000 * (float)((int)(1000.0f * 3.14159265f / 180.0f * 57.29578f)))))) / 1000.0f / 1000.0f / 1000.0f;
                float f = ((float)((int)(1000 * (float)((int)(1000 * (float)((int)(1000.0f * 3.14159265f / 180.0f * 57.29578f)))))) / 1000.0f / 1000.0f / 1000.0f;
                float g = ((float)((int)(1000 * (float)((int)(1000 * (float)((int)(1000.0f * 3.14159265f / 180.0f * 57.29578f)))))) / 1000.0f / 1000.0f / 1000.0f;
                float h = d + 2;
                float D = 1 / (c * h * e + f * g - f * h * A);
                float l = ((float)((int)(1000 * (float)((int)(1000 * (float)((int)(1000.0f * 3.14159265f / 180.0f * 57.29578f)))))) / 1000.0f / 1000.0f / 1000.0f;
                float m = ((float)((int)(1000 * (float)((int)(1000 * (float)((int)(1000.0f * 3.14159265f / 180.0f * 57.29578f)))))) / 1000.0f / 1000.0f / 1000.0f;
                float n = ((float)((int)(1000 * (float)((int)(1000 * (float)((int)(1000.0f * 3.14159265f / 180.0f * 57.29578f)))))) / 1000.0f / 1000.0f / 1000.0f;
                int x = 40 + 30 * D * (l * h * m - n * g);
                int y = 12 + 15 * D * (l * h * A + n * e);
                int o = x + 80 * y;
                int N = 8 * ((f * e - c * d * g) * m - c * d * e - f * g - l * d * A);
                if (22 > y && y > 0 && x > 0 && 80 > x && D > z[o]) {
                    z[o] = D;
                    output[o] = L".,-~:;=!*#$@"[N > 0 ? N : 0];
                }
            }
        }
        
        /* Display donut (simplified for demo) */
        for (UINTN k = 0; k < 20; k++) {
            set_cursor(7, 3 + k);
            CHAR16 line[70];
            for (UINTN m = 0; m < 69; m++) {
                line[m] = (k * 69 + m < 1760) ? output[k * 69 + m] : L' ';
            }
            line[69] = 0;
            ConOut->OutputString(ConOut, line);
        }
        
        A += 0.04f;
        B += 0.02f;
        
        /* Small delay */
        BS->Stall(50000);  /* 50ms delay */
    }
}

/* Main UEFI entry point */
EFI_STATUS EFIAPI efi_main(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE *SystemTable) {
    EFI_INPUT_KEY key;
    BOOLEAN running = TRUE;
    BOOLEAN was_left_button = FALSE;
    
    /* Initialize GNU-EFI library */
    InitializeLib(ImageHandle, SystemTable);
    
    /* Store global references */
    ST = SystemTable;
    BS = SystemTable->BootServices;
    ConIn = SystemTable->ConIn;
    ConOut = SystemTable->ConOut;
    
    /* Disable watchdog timer */
    BS->SetWatchdogTimer(0, 0, 0, NULL);
    
    /* Initialize mouse support */
    clear_screen();
    init_mouse();
    
    /* Initialize notepad buffer */
    for (UINTN i = 0; i < MAX_LINES; i++) {
        notepad_buffer[i][0] = 0;
    }
    notepad_lines = 1;
    
    /* Main menu loop */
    while (running) {
        clear_screen();
        draw_desktop();  /* Draw wallpaper pattern */
        draw_topbar();
        
        /* Modern GNOME-style application grid */
        Window menu_win;
        init_window(&menu_win, 20, 6, 40, 14, L" Applications ");
        ConOut->SetAttribute(ConOut, EFI_TEXT_ATTR(EFI_YELLOW, EFI_BLACK));
        draw_window(&menu_win);
        
        /* Draw app cards in a grid */
        ConOut->SetAttribute(ConOut, EFI_TEXT_ATTR(EFI_WHITE, EFI_BLUE));
        
        /* Row 1 */
        set_cursor(24, 8);
        ConOut->OutputString(ConOut, L"\u270e Notepad");
        set_cursor(44, 8);
        ConOut->OutputString(ConOut, L"\u2211 Calculator");
        
        /* Row 2 */
        set_cursor(24, 11);
        ConOut->OutputString(ConOut, L"\u2630 Editor");
        set_cursor(44, 11);
        ConOut->OutputString(ConOut, L"\u25cf Donut");
        
        /* Row 3 */
        set_cursor(24, 14);
        ConOut->SetAttribute(ConOut, EFI_TEXT_ATTR(EFI_LIGHTRED, EFI_BLUE));
        ConOut->OutputString(ConOut, L"\u26d4 Quit");
        
        ConOut->SetAttribute(ConOut, EFI_TEXT_ATTR(EFI_LIGHTGRAY, EFI_BLACK));
        set_cursor(22, 17);
        ConOut->OutputString(ConOut, L"Click an app or press N/C/E/D/Q");
        
        draw_dock();
        
        /* Draw cursor with modern pointer */
        set_cursor(cursor.x, cursor.y);
        ConOut->SetAttribute(ConOut, EFI_TEXT_ATTR(EFI_WHITE, EFI_BLACK));
        if (mouse_available) {
            ConOut->OutputString(ConOut, L"\u25b6");  /* Right pointer for mouse */
        } else {
            ConOut->OutputString(ConOut, L"+");  /* Crosshair for keyboard */
        }
        ConOut->SetAttribute(ConOut, COLOR_NORMAL);
        
        /* Poll mouse */
        if (mouse_available) {
            poll_mouse();
            
            /* Detect clicks on dock icons */
            if (mouse_state.left_button && !was_left_button) {
                /* Check dock icon clicks (y = 24) */
                if (cursor.y == 24) {
                    if (cursor.x >= 15 && cursor.x <= 16) {  /* Notepad */
                        app_notepad();
                        continue;
                    } else if (cursor.x >= 19 && cursor.x <= 20) {  /* Calc */
                        app_calc();
                        continue;
                    } else if (cursor.x >= 23 && cursor.x <= 24) {  /* Editor */
                        app_editor();
                        continue;
                    } else if (cursor.x >= 27 && cursor.x <= 28) {  /* Donut */
                        app_donut();
                        continue;
                    } else if (cursor.x >= 31 && cursor.x <= 32) {  /* Quit */
                        running = FALSE;
                        continue;
                    }
                }
                
                /* Check app grid clicks */
                if (cursor_in_area(24, 8, 10, 1)) {  /* Notepad */
                    app_notepad();
                    continue;
                } else if (cursor_in_area(44, 8, 12, 1)) {  /* Calculator */
                    app_calc();
                    continue;
                } else if (cursor_in_area(24, 11, 8, 1)) {  /* Editor */
                    app_editor();
                    continue;
                } else if (cursor_in_area(44, 11, 8, 1)) {  /* Donut */
                    app_donut();
                    continue;
                } else if (cursor_in_area(24, 14, 6, 1)) {  /* Quit */
                    running = FALSE;
                    continue;
                }
            }
            was_left_button = mouse_state.left_button;
        }
        
        /* Check for keyboard input (non-blocking) */
        EFI_STATUS status = BS->CheckEvent(ConIn->WaitForKey);
        if (!EFI_ERROR(status)) {
            ConIn->ReadKeyStroke(ConIn, &key);
            
            /* Handle arrow keys for cursor movement (keyboard fallback) */
            if (key.ScanCode == SCAN_UP && cursor.y > 1) {
                cursor.y--;
                mouse_state.y = cursor.y;
            } else if (key.ScanCode == SCAN_DOWN && cursor.y < (INTN)(SCREEN_HEIGHT - 2)) {
                cursor.y++;
                mouse_state.y = cursor.y;
            } else if (key.ScanCode == SCAN_LEFT && cursor.x > 0) {
                cursor.x--;
                mouse_state.x = cursor.x;
            } else if (key.ScanCode == SCAN_RIGHT && cursor.x < (INTN)(SCREEN_WIDTH - 1)) {
                cursor.x++;
                mouse_state.x = cursor.x;
            }
            /* Handle menu selections */
            else if (key.UnicodeChar == L'n' || key.UnicodeChar == L'N') {
                app_notepad();
            } else if (key.UnicodeChar == L'c' || key.UnicodeChar == L'C') {
                app_calc();
            } else if (key.UnicodeChar == L'e' || key.UnicodeChar == L'E') {
                app_editor();
            } else if (key.UnicodeChar == L'd' || key.UnicodeChar == L'D') {
                app_donut();
            } else if (key.UnicodeChar == L'q' || key.UnicodeChar == L'Q') {
                running = FALSE;
            }
        }
        
        /* Small delay to prevent CPU spinning */
        BS->Stall(50000);  /* 50ms */
    }
    
    clear_screen();
    ConOut->OutputString(ConOut, L"Goodbye from ASCII-OS!\r\n");
    
    return EFI_SUCCESS;
}
