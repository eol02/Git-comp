#include "common.h"
#include <Windows.h>
#include <string.h>

HWND Member[MAX_MEMBERS] = { 0 };
HWND Contributor[MAX_MEMBERS] = { 0 };
HWND EventList[MAX_EVENTS] = { 0 };
HWND TransferList[MAX_MEMBERS] = { 0 };
int Member_origin[MAX_MEMBERS] = { 0 };
int Member_index = 0;
int transfer_count = 0;
int editing_event_idx = -1;
int is_member_edit_mode = 0;
char filename[TITLE_LEN + 5];

HWND main_hwnd = NULL;
HWND MainPage_hwnd = NULL;
HWND GroupManagePage_hwnd = NULL;
HWND CreateGroupPage_hwnd = NULL;
HWND EventRegisterPage_hwnd = NULL;
HWND FileListContent_hwnd = NULL;
HWND MemberContent_hwnd = NULL;
HWND MemberListContent_hwnd = NULL;
HWND EventListContent_hwnd = NULL;
HWND member_count_hwnd = NULL;
HWND Payer_hwnd = NULL;
HWND TransferContent_hwnd = NULL;
HWND SettlementPage_hwnd = NULL;
HWND InputTitle_hwnd = NULL;

LRESULT CALLBACK Default_Proc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK Page_Proc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK ScrollPanel_Proc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK FileContent_Proc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK EventContent_Proc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
void RegisterPageClass(HINSTANCE hInstance);
void RegisterScrollPanelClass(HINSTANCE hInstance);
void RegisterFileContentClass(HINSTANCE hInstance);
void RegisterEventContentClass(HINSTANCE hInstance);
HWND CreatePageWindow(HINSTANCE hInstance, HWND parent);
HWND CreateScrollPanel(HINSTANCE hInstance, HWND parent, int nMax, int y, int height);
void LoadMemberList(HINSTANCE hInstance, HWND parent);
void LoadEventList(HINSTANCE hInstance, HWND parent);
void LoadTransferList(HINSTANCE hInstance, HWND parent);
void LoadFileList(HINSTANCE hInstance, HWND parent);
HWND AddMemberList(HINSTANCE hInstance, HWND parent);
void DeleteMemberList(HWND Member[]);
int SignupMember(HWND Member[], char Signup[][NAME_LEN]);
HWND MainPage(HINSTANCE hInstance, HWND parent);
HWND CreateGroupPage(HINSTANCE hInstance, HWND parent);
HWND GroupManagePage(HINSTANCE hInstance, HWND parent);
HWND EventRegisterPage(HINSTANCE hInstance, HWND parent);
HWND SettlementPage(HINSTANCE hInstance, HWND parent);
void UpdateMemberCount(void);
void LoadPayer(void);
int SubmitEvent(void);
int TitleSave(void);
void UpdateCostInputState(void);
void LoadEventToForm(int idx);
void LoadExistingMembers(HINSTANCE hInstance, HWND parent);
int IsMemberInEvents(int member_idx);
int SaveMemberChanges(HWND Member[]);
void ResetMemory(void);

int WINAPI wWinMain(
    HINSTANCE hInstance,
    HINSTANCE hPrevInstance,
    PWSTR pCmdLine,
    int nCmdShow) {
    const wchar_t MAIN_CLASS[] = L"Main_Class";

    srand((unsigned int)time(NULL)); // 난수 초기화

    WNDCLASSW wc = {0}; // 메인 창 클래스

    wc.lpfnWndProc = Default_Proc;
    wc.hInstance = hInstance;
    wc.lpszClassName = MAIN_CLASS;

    RegisterClassW(&wc); // 창 클래스 등록
    RegisterPageClass(hInstance);
    RegisterScrollPanelClass(hInstance);
    RegisterFileContentClass(hInstance);
    RegisterEventContentClass(hInstance);

    main_hwnd = CreateWindowExW( // 메인 창 생성
        0,
        MAIN_CLASS,
        L"FAIRLY",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        700,
        800,
        NULL,
        NULL,
        hInstance,
        NULL);

    if (main_hwnd == NULL) {
        return 0;
    }

    MainPage_hwnd = MainPage(hInstance, main_hwnd);
    GroupManagePage_hwnd = GroupManagePage(hInstance, main_hwnd);

    ShowWindow(main_hwnd, SW_SHOW);
    ShowWindow(MainPage_hwnd, SW_SHOW);

    MSG msg = {0};

    while (GetMessage(&msg, NULL, 0, 0) > 0) { // 메세지 루프
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return 0;
}

LRESULT CALLBACK Default_Proc( // 기본 창 프로시저
    HWND hwnd,
    UINT uMsg,
    WPARAM wParam,
    LPARAM lParam) {
    switch (uMsg) {
    case WM_SIZE: {
        int width = LOWORD(lParam);
        int height = HIWORD(lParam);

        return 0;
    }

    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(hwnd, uMsg, wParam, lParam);
}

LRESULT CALLBACK Page_Proc( // 페이지 창 프로시저
    HWND hwnd,
    UINT uMsg,
    WPARAM wParam,
    LPARAM lParam) {
    switch (uMsg) {
    case WM_COMMAND:
        if (HIWORD(wParam) == BN_CLICKED) {
            switch (LOWORD(wParam)) {
            case 1001:
                is_member_edit_mode = 0;
                Member_index = 0;
                memset(Member, 0, sizeof(Member));
                DestroyWindow(MainPage_hwnd);
                CreateGroupPage_hwnd = CreateGroupPage(GetModuleHandleW(NULL), main_hwnd);
                ShowWindow(CreateGroupPage_hwnd, SW_SHOW);
                break;

            case 2001: { // 수정: NULL 방지 추가
                HWND new_item = AddMemberList(GetModuleHandleW(NULL), MemberContent_hwnd);
                if (new_item != NULL) {
                    Member[Member_index] = new_item;
                    Member_origin[Member_index] = -1;
                    ShowWindow(Member[Member_index], SW_SHOW);
                    Member_index++;
                }
                break;
            }

            case 2002:
                DeleteMemberList(Member);
                break;

            case 2005:
                if (is_member_edit_mode == 1) {
                    if (SaveMemberChanges(Member) == 1) {
                        is_member_edit_mode = 0;
                        DestroyWindow(CreateGroupPage_hwnd);
                        CreateGroupPage_hwnd = NULL;
                        Member_index = 0;
                        memset(Member, 0, sizeof(Member));
                        UpdateMemberCount();
                        LoadEventList(GetModuleHandleW(NULL), EventListContent_hwnd);
                        ShowWindow(GroupManagePage_hwnd, SW_SHOW);
                    }
                } else {
                    if (SignupMember(Member, members) == 1) {
                        if (TitleSave() == 1) {
                            UpdateMemberCount();
                            DestroyWindow(CreateGroupPage_hwnd);
                            Member_index = 0;
                            memset(Member, 0, sizeof(Member));
                            GroupManagePage_hwnd = GroupManagePage(GetModuleHandleW(NULL), main_hwnd);
                            LoadEventList(GetModuleHandleW(NULL), EventListContent_hwnd);
                            ShowWindow(GroupManagePage_hwnd, SW_SHOW);
                        }
                    }
                }

                break;

            case 2007:
                DestroyWindow(CreateGroupPage_hwnd);
                Member_index = 0;
                memset(Member, 0, sizeof(Member));
                if (is_member_edit_mode == 1) {
                    is_member_edit_mode = 0;
                    ShowWindow(GroupManagePage_hwnd, SW_SHOW);
                } else {
                    MainPage_hwnd = MainPage(GetModuleHandleW(NULL), main_hwnd);
                    ShowWindow(MainPage_hwnd, SW_SHOW);
                }
                break;

            case 3003:
                if (SubmitEvent()) {
                    editing_event_idx = -1;
                    DestroyWindow(EventRegisterPage_hwnd);
                    EventRegisterPage_hwnd = NULL;
                    LoadEventList(GetModuleHandleW(NULL), EventListContent_hwnd);
                    ShowWindow(GroupManagePage_hwnd, SW_SHOW);
                }
                break;

            case 3004:
                editing_event_idx = -1;
                DestroyWindow(EventRegisterPage_hwnd);
                EventRegisterPage_hwnd = NULL;
                ShowWindow(GroupManagePage_hwnd, SW_SHOW);
                break;

            case 3005:
                UpdateCostInputState();
                break;

            case 3010:
                if (editing_event_idx >= 0) {
                    if (MessageBoxW(main_hwnd, L"이 지출 내역을 삭제하시겠습니까?", L"삭제 확인",
                                    MB_YESNO | MB_ICONQUESTION) == IDYES) {
                        if (delete_event(editing_event_idx)) {
                            editing_event_idx = -1;
                            DestroyWindow(EventRegisterPage_hwnd);
                            EventRegisterPage_hwnd = NULL;
                            LoadEventList(GetModuleHandleW(NULL), EventListContent_hwnd);
                            ShowWindow(GroupManagePage_hwnd, SW_SHOW);
                        } else {
                            MessageBoxW(main_hwnd, L"지출 삭제에 실패하였습니다.", L"삭제 오류",
                                        MB_OK | MB_ICONWARNING);
                        }
                    }
                }
                break;

            case 4001:
                is_member_edit_mode = 1;
                Member_index = 0;
                memset(Member, 0, sizeof(Member));
                CreateGroupPage_hwnd = CreateGroupPage(GetModuleHandleW(NULL), main_hwnd);
                ShowWindow(GetDlgItem(CreateGroupPage_hwnd, 2006), SW_HIDE);
                ShowWindow(GetDlgItem(CreateGroupPage_hwnd, 2008), SW_HIDE);
                SetWindowTextW(GetDlgItem(CreateGroupPage_hwnd, 2005), L"저장");
                LoadExistingMembers(GetModuleHandleW(NULL), MemberContent_hwnd);
                ShowWindow(GroupManagePage_hwnd, SW_HIDE);
                ShowWindow(CreateGroupPage_hwnd, SW_SHOW);
                break;

            case 4002:
                editing_event_idx = -1;
                EventRegisterPage_hwnd = EventRegisterPage(GetModuleHandleW(NULL), main_hwnd);
                LoadPayer();
                LoadMemberList(GetModuleHandleW(NULL), MemberListContent_hwnd);
                UpdateCostInputState();
                ShowWindow(GroupManagePage_hwnd, SW_HIDE);
                ShowWindow(EventRegisterPage_hwnd, SW_SHOW);
                break;

            case 4003:
                SettlementPage_hwnd = SettlementPage(GetModuleHandleW(NULL), main_hwnd);
                calculate(events, member_count, event_count);
                transfer_count = optimizeTransfers(member_count);
                LoadTransferList(GetModuleHandleW(NULL), TransferContent_hwnd);
                ShowWindow(GroupManagePage_hwnd, SW_HIDE);
                ShowWindow(SettlementPage_hwnd, SW_SHOW);
                break;

            case 4004:
                if (saveData(filename) != 1) {
                    MessageBoxW(main_hwnd, L"저장에 실패하였습니다.", L"저장 오류",
                        MB_OK | MB_ICONWARNING);
                }
                
                else {
                    MessageBoxW(main_hwnd, L"저장이 완료되었습니다.", L"저장 성공",
                        MB_OK | MB_ICONWARNING);
                }

                break;

            case 4005:
                DestroyWindow(GroupManagePage_hwnd);
                ResetMemory();
                MainPage_hwnd = MainPage(GetModuleHandleW(NULL), main_hwnd);
                ShowWindow(MainPage_hwnd, SW_SHOW);
                break;

            case 5001:
                DestroyWindow(SettlementPage_hwnd);
                SettlementPage_hwnd = NULL;
                ShowWindow(GroupManagePage_hwnd, SW_SHOW);
                break;
            }
        }
        break; // 수정(추가)

    case WM_CTLCOLORSTATIC:
        SetBkColor((HDC)wParam, GetSysColor(COLOR_WINDOW));
        return (LRESULT)GetSysColorBrush(COLOR_WINDOW);
    }

    return DefWindowProcW(hwnd, uMsg, wParam, lParam);
}

LRESULT CALLBACK ScrollPanel_Proc( // 스크롤 패널 프로시저
    HWND hwnd,
    UINT uMsg,
    WPARAM wParam,
    LPARAM lParam) {
    SCROLLINFO si = {0};

    si.cbSize = sizeof(SCROLLINFO);
    si.fMask = SIF_ALL;
    GetScrollInfo(hwnd, SB_VERT, &si);

    switch (uMsg) {
    case WM_VSCROLL:
        switch (LOWORD(wParam)) {
        case SB_LINEUP:
            si.nPos -= 10;
            break;

        case SB_LINEDOWN:
            si.nPos += 10;
            break;

        case SB_PAGEUP:
            si.nPos -= (int)si.nPage;
            break;

        case SB_PAGEDOWN:
            si.nPos += (int)si.nPage;
            break;

        case SB_THUMBTRACK:
            si.nPos = si.nTrackPos;
            break;
        }

        si.nPos = SetScrollInfo(hwnd, SB_VERT, &si, TRUE);
        SetWindowPos(GetWindow(hwnd, GW_CHILD), NULL,
                     0, -si.nPos, 0, 0,
                     SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        return 0;

    case WM_MOUSEWHEEL:
        si.nPos -= GET_WHEEL_DELTA_WPARAM(wParam);
        si.nPos = SetScrollInfo(hwnd, SB_VERT, &si, TRUE);
        SetWindowPos(GetWindow(hwnd, GW_CHILD), NULL,
                     0, -si.nPos, 0, 0,
                     SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        return 0;
    }

    return DefWindowProcW(hwnd, uMsg, wParam, lParam);
}

LRESULT CALLBACK FileContent_Proc( //파일 목록 프로시저
    HWND hwnd,
    UINT uMsg,
    WPARAM wParam,
    LPARAM lParam) {
    wchar_t file[TITLE_LEN + 5];

    switch (uMsg) {
        case WM_COMMAND:
            if (HIWORD(wParam) == BN_CLICKED) {
                GetWindowTextW((HWND)lParam, file, TITLE_LEN + 5);
                WideCharToMultiByte(CP_UTF8, 0, file, -1, filename, sizeof(filename), NULL, NULL);

                strcat_s(filename, sizeof(filename), ".txt");
                loadData(filename);
                UpdateMemberCount();
                DestroyWindow(MainPage_hwnd);
                GroupManagePage_hwnd = GroupManagePage(GetModuleHandleW(NULL), main_hwnd);
                LoadEventList(GetModuleHandleW(NULL), EventListContent_hwnd);
                ShowWindow(GroupManagePage_hwnd, SW_SHOW);
            }
            return 0;
    }

    return DefWindowProcW(hwnd, uMsg, wParam, lParam);
}

LRESULT CALLBACK EventContent_Proc( // 이벤트 목록 프로시저
    HWND hwnd,
    UINT uMsg,
    WPARAM wParam,
    LPARAM lParam) {
    switch (uMsg) {
    case WM_COMMAND:
        if (HIWORD(wParam) == BN_CLICKED) {
            for (int i = 0; i < event_count; i++) {
                if (EventList[i] == (HWND)lParam) {
                    editing_event_idx = i;
                    EventRegisterPage_hwnd = EventRegisterPage(GetModuleHandleW(NULL), main_hwnd);
                    LoadPayer();
                    LoadMemberList(GetModuleHandleW(NULL), MemberListContent_hwnd);
                    UpdateCostInputState();
                    LoadEventToForm(i);
                    ShowWindow(GroupManagePage_hwnd, SW_HIDE);
                    ShowWindow(EventRegisterPage_hwnd, SW_SHOW);
                    break;
                }
            }
        }
        return 0;
    }

    return DefWindowProcW(hwnd, uMsg, wParam, lParam);
}

void RegisterPageClass(HINSTANCE hInstance) { // 페이지 클래스 등록 함수
    WNDCLASSW wc = {0};

    wc.lpfnWndProc = Page_Proc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"Page_Class";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    RegisterClassW(&wc);
}

void RegisterScrollPanelClass(HINSTANCE hInstance) { // 스크롤 패널 클래스 등록 함수
    WNDCLASSW wc = {0};

    wc.lpfnWndProc = ScrollPanel_Proc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"ScrollPanel_Class";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    RegisterClassW(&wc);
}

void RegisterFileContentClass(HINSTANCE hInstance) { // 파일 목록 클래스 등록 함수
    WNDCLASSW wc = { 0 };

    wc.lpfnWndProc = FileContent_Proc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"FileContent_Class";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    RegisterClassW(&wc);
}

void RegisterEventContentClass(HINSTANCE hInstance) { // 이벤트 목록 클래스 등록 함수
    WNDCLASSW wc = { 0 };

    wc.lpfnWndProc = EventContent_Proc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"EventContent_Class";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    RegisterClassW(&wc);
}

HWND CreatePageWindow(HINSTANCE hInstance, HWND parent) { // 페이지 창 생성 함수
    RECT rect;
    GetClientRect(parent, &rect);

    return CreateWindowExW(
        0,
        L"Page_Class",
        NULL,
        WS_CHILD,
        0,
        0,
        rect.right,
        rect.bottom,
        parent,
        NULL,
        hInstance,
        NULL);
}

HWND CreateScrollPanel(HINSTANCE hInstance, HWND parent, int nMax, int y, int height) { // 스크롤 패널 생성 함수
    SCROLLINFO si = {0};

    HWND ScrollPanel_hwnd = CreateWindowExW(
        0,
        L"ScrollPanel_Class",
        NULL,
        WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL,
        40,
        y,
        600,
        height,
        parent,
        NULL,
        hInstance,
        NULL);

    si.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
    si.nMin = 0;
    si.nMax = nMax;
    si.nPage = 350;
    si.nPos = 0;

    SetScrollInfo(ScrollPanel_hwnd, SB_VERT, &si, TRUE);

    return ScrollPanel_hwnd;
}

HWND AddMemberList(HINSTANCE hInstance, HWND parent) { // 멤버 목록 추가 함수
    if (Member_index >= MAX_MEMBERS) {
        MessageBoxW(main_hwnd, L"입력 범위를 초과하였습니다.", L"입력 오류",
                    MB_OK | MB_ICONWARNING);
        return NULL; // 수정: 오류 반환 추가
    }

    else {
        HWND Member = CreateWindowExW(
            0,
            L"STATIC",
            NULL,
            WS_CHILD | WS_BORDER,
            15,
            10 + Member_index * (55 + 5),
            550,
            55,
            parent,
            NULL,
            hInstance,
            NULL);

        CreateWindowExW(
            WS_EX_CLIENTEDGE,
            L"EDIT",
            NULL,
            WS_VISIBLE | WS_CHILD | ES_AUTOHSCROLL,
            40,
            15,
            450,
            20,
            Member,
            (HMENU)2004,
            hInstance,
            NULL);

        CreateWindowExW(
            0,
            L"BUTTON",
            NULL,
            WS_VISIBLE | WS_CHILD | BS_AUTOCHECKBOX,
            10,
            20,
            15,
            15,
            Member,
            (HMENU)2003,
            hInstance,
            NULL);

        return Member;
    }
}

void LoadMemberList(HINSTANCE hInstance, HWND parent) { // 이벤트 페이지에 멤버 리스트 불러오기
    wchar_t name[NAME_LEN];

    for (int i = 0; i < member_count; i++) {
        MultiByteToWideChar(CP_UTF8, 0, members[i], -1, name, NAME_LEN);

        HWND Contributor_hwnd = CreateWindowExW(
            0,
            L"STATIC",
            NULL,
            WS_CHILD | WS_BORDER | WS_VISIBLE,
            15,
            10 + i * (55 + 10),
            550,
            55,
            parent,
            NULL,
            hInstance,
            NULL);

        HWND name_hwnd = CreateWindowExW(
            0,
            L"STATIC",
            NULL,
            WS_CHILD | WS_VISIBLE | SS_LEFT,
            30,
            17,
            70,
            20,
            Contributor_hwnd,
            NULL,
            hInstance,
            NULL);

        CreateWindowExW(
            0,
            L"BUTTON",
            NULL,
            WS_VISIBLE | WS_CHILD | BS_AUTOCHECKBOX,
            10,
            20,
            15,
            15,
            Contributor_hwnd,
            (HMENU)3006,
            hInstance,
            NULL);

        CreateWindowExW(
            WS_EX_CLIENTEDGE,
            L"EDIT",
            NULL,
            WS_VISIBLE | WS_CHILD | ES_AUTOHSCROLL | WS_BORDER | ES_NUMBER | ES_RIGHT,
            340,
            14,
            160,
            25,
            Contributor_hwnd,
            (HMENU)3007,
            hInstance,
            NULL);

        CreateWindowExW(
            0,
            L"STATIC",
            L"원",
            WS_CHILD | WS_VISIBLE | SS_LEFT,
            508,
            17,
            25,
            20,
            Contributor_hwnd,
            (HMENU)3008,
            hInstance,
            NULL);

        SetWindowTextW(name_hwnd, name);
        Contributor[i] = Contributor_hwnd;
    }
}

void LoadEventList(HINSTANCE hInstance, HWND parent) { //그룹 관리 페이지에 이벤트 목록 불러오기
    wchar_t title[TITLE_LEN];
    wchar_t name[NAME_LEN];
    wchar_t label[TITLE_LEN + NAME_LEN + 20];

    for (int i = 0; i < MAX_EVENTS; i++) {
        if (EventList[i] != NULL) {
            DestroyWindow(EventList[i]);
            EventList[i] = NULL;
        }
    }

    for (int i = event_count - 1; i >= 0; i--) {
        MultiByteToWideChar(CP_UTF8, 0, events[i].title, -1, title, TITLE_LEN);
        MultiByteToWideChar(CP_UTF8, 0, members[events[i].payer], -1, name, NAME_LEN);
        swprintf_s(label, sizeof(label) / sizeof(label[0]), L"%ls   (결제자: %ls)", title, name);

        HWND EventList_hwnd = CreateWindowExW(
            0,
            L"BUTTON",
            label,
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | BS_FLAT,
            15,
            10 + (event_count - 1 - i) * (55 + 10),
            550,
            55,
            parent,
            NULL,
            hInstance,
            NULL);

        EventList[i] = EventList_hwnd;
    }
}

void LoadFileList(HINSTANCE hInstance, HWND parent) { //파일 목록 출력
    int count = 0;

    WIN32_FIND_DATAW fd = { 0 };

    HANDLE hFind = FindFirstFileW(L"*.txt", &fd);

    if (hFind != INVALID_HANDLE_VALUE) {
        fd.cFileName[wcslen(fd.cFileName) - 4] = L'\0';

        HWND FileList_hwnd = CreateWindowExW(
            0,
            L"BUTTON",
            fd.cFileName,
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | BS_FLAT,
            15,
            10,
            550,
            55,
            parent,
            NULL,
            hInstance,
            NULL
        );

        count++;

        while (FindNextFileW(hFind, &fd) && count < 100) {
            fd.cFileName[wcslen(fd.cFileName) - 4] = L'\0';

            HWND FileList_hwnd = CreateWindowExW(
                0,
                L"BUTTON",
                fd.cFileName,
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | BS_FLAT,
                15,
                10 + count * (55 + 10),
                550,
                55,
                parent,
                NULL,
                hInstance,
                NULL
            );

            count++;
        }

        FindClose(hFind);
    }
}

void LoadTransferList(HINSTANCE hInstance, HWND parent) { //정산 목록 출력
    wchar_t fromname[NAME_LEN];
    wchar_t toname[NAME_LEN];
    wchar_t transfer[NAME_LEN * 2 + 5];
    wchar_t amount[20];

    static HFONT hFont = NULL;

    if (hFont == NULL) {
        hFont = CreateFontW(
            -20, 0, 0, 0,
            FW_NORMAL,
            FALSE, FALSE, FALSE,
            DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY,
            DEFAULT_PITCH | FF_DONTCARE,
            L"맑은 고딕"
        );
    }

    for (int i = 0; i < transfer_count; i++) {
        MultiByteToWideChar(CP_UTF8, 0, members[trans[i].from], -1, fromname, NAME_LEN);

        MultiByteToWideChar(CP_UTF8, 0, members[trans[i].to], -1, toname, NAME_LEN);

        swprintf_s(transfer, NAME_LEN * 2 + 5, L"%ls \u2192 %ls", fromname, toname);

        swprintf_s(amount, 20, L"%d원", trans[i].amount);

        HWND TransferList_hwnd = CreateWindowExW(
            0,
            L"STATIC",
            NULL,
            WS_CHILD | WS_BORDER | WS_VISIBLE,
            15,
            10 + i * (55 + 10),
            550,
            55,
            parent,
            NULL,
            hInstance,
            NULL
        );

        HWND relation_hwnd = CreateWindowExW(
            0,
            L"STATIC",
            transfer,
            WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE,
            20,
            0,
            330,
            53,
            TransferList_hwnd,
            NULL,
            hInstance,
            NULL
        );

        HWND amount_hwnd = CreateWindowExW(
            0,
            L"STATIC",
            amount,
            WS_CHILD | WS_VISIBLE | SS_RIGHT | SS_CENTERIMAGE,
            350,
            0,
            178,
            53,
            TransferList_hwnd,
            NULL,
            hInstance,
            NULL
        );

        SendMessageW(relation_hwnd, WM_SETFONT,
            (WPARAM)hFont, TRUE);

        SendMessageW(amount_hwnd, WM_SETFONT,
            (WPARAM)hFont, TRUE);

        TransferList[i] = TransferList_hwnd;
    }
}

void DeleteMemberList(HWND Member[]) { // 멤버 목록 삭제 함수
    int blocked = 0;

    for (int i = Member_index - 1; i >= 0; i--) {
        if (SendMessageW(GetDlgItem(Member[i], 2003), BM_GETCHECK, 0, 0) == BST_CHECKED) {
            if (is_member_edit_mode == 1 && Member_origin[i] >= 0 && IsMemberInEvents(Member_origin[i])) {
                blocked = 1;
                continue;
            }

            DestroyWindow(Member[i]);

            for (int j = i; j < Member_index - 1; j++) { // 수정: Member_index에 - 1 추가(마지막 칸에서 범위 초과 방지)
                Member[j] = Member[j + 1];
                Member_origin[j] = Member_origin[j + 1];

                SetWindowPos(Member[j], NULL,
                             15, 10 + j * (55 + 5), 0, 0,
                             SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
            }

            Member_index--;
        }
    }

    if (blocked) {
        MessageBoxW(main_hwnd, L"이벤트 내에 있어 삭제가 불가능합니다.", L"삭제 오류",
                    MB_OK | MB_ICONWARNING);
    }
}

int SignupMember(HWND Member[], char Signup[][NAME_LEN]) { // 멤버 등록 함수
    wchar_t tmp[NAME_LEN];
    char utf8_name[NAME_LEN];

    if (Member_index == 0) {
        MessageBoxW(main_hwnd, L"멤버가 없습니다.", L"생성 오류",
                    MB_OK | MB_ICONWARNING);
        return 0;
    }

    else
        for (int i = 0; i < Member_index; i++) {
            if (GetWindowTextLengthW(GetDlgItem(Member[i], 2004)) == 0) {
                MessageBoxW(main_hwnd, L"이름을 입력해주세요.", L"입력 오류",
                            MB_OK | MB_ICONWARNING);

                return 0;
            }

            else if (GetWindowTextLengthW(GetDlgItem(Member[i], 2004)) >= NAME_LEN) {
                MessageBoxW(main_hwnd, L"입력 범위를 초과하였습니다.", L"입력 오류",
                            MB_OK | MB_ICONWARNING);

                return 0;
            }

            // 한글 입력시에 UTF-8에서의 바이트 크기를 검사하여 오류 점검 (한글 최대 6글자)
            GetWindowTextW(GetDlgItem(Member[i], 2004), tmp, NAME_LEN);
            int utf8_bytes = WideCharToMultiByte(CP_UTF8, 0, tmp, -1, NULL, 0, NULL, NULL);
            if (utf8_bytes == 0 || utf8_bytes > NAME_LEN) {
                MessageBoxW(main_hwnd, L"한글 이름이 너무 깁니다.", L"입력 오류",
                            MB_OK | MB_ICONWARNING);
                return 0;
            }
        }

    member_count = 0;
    memset(members, 0, sizeof(members));

    for (int i = 0; i < Member_index; i++) {
        GetWindowTextW(GetDlgItem(Member[i], 2004), tmp, NAME_LEN);

        WideCharToMultiByte(
            CP_UTF8,
            0,
            tmp,
            -1,
            utf8_name,
            NAME_LEN,
            NULL,
            NULL);

        if (!add_member(utf8_name)) {
            member_count = 0;
            memset(members, 0, sizeof(members));
            MessageBoxW(main_hwnd, L"멤버 등록에 실패하였습니다.", L"등록 오류",
                        MB_OK | MB_ICONWARNING);
            return 0;
        }
    }

    return 1;
}

HWND MainPage(HINSTANCE hInstance, HWND parent) { // 메인 페이지
    HWND MainPage_hwnd = CreatePageWindow(hInstance, parent);
    HWND FileListPanel_hwnd = CreateScrollPanel(hInstance, MainPage_hwnd, 6020, 350, 350);

    FileListContent_hwnd = CreateWindowExW(
        0,
        L"FileContent_Class",
        NULL,
        WS_CHILD | WS_VISIBLE,
        0,
        0,
        600,
        6020,
        FileListPanel_hwnd,
        NULL,
        hInstance,
        NULL);

    LoadFileList(hInstance, FileListContent_hwnd);

    CreateWindowExW(
        0,
        L"BUTTON",
        L"새 모임 생성",
        WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        50,
        200,
        200,
        40,
        MainPage_hwnd,
        (HMENU)1001,
        hInstance,
        NULL);

    CreateWindowExW(
        0,
        L"STATIC",
        L"기존 모임 관리",
        WS_CHILD | WS_VISIBLE | SS_LEFT,
        45,
        320,
        130,
        20,
        MainPage_hwnd,
        NULL,
        hInstance,
        NULL);

    return MainPage_hwnd;
}

HWND CreateGroupPage(HINSTANCE hInstance, HWND parent) { // 그룹 생성 페이지 함수
    HWND CreateGroupPage_hwnd = CreatePageWindow(hInstance, parent);

    HWND ScrollPanel_hwnd = CreateScrollPanel(hInstance, CreateGroupPage_hwnd, 6020, 250, 350);

    MemberContent_hwnd = CreateWindowExW(
        0,
        L"STATIC",
        NULL,
        WS_CHILD | WS_VISIBLE,
        0,
        0,
        600,
        6020,
        ScrollPanel_hwnd,
        NULL,
        hInstance,
        NULL);

    CreateWindowExW(
        0,
        L"BUTTON",
        L"+",
        WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        100,
        220,
        17,
        17,
        CreateGroupPage_hwnd,
        (HMENU)2001,
        hInstance,
        NULL);

    CreateWindowExW(
        0,
        L"BUTTON",
        L"-",
        WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        123,
        220,
        17,
        17,
        CreateGroupPage_hwnd,
        (HMENU)2002,
        hInstance,
        NULL);

    CreateWindowExW(
        0,
        L"BUTTON",
        L"생성",
        WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        530,
        650,
        100,
        35,
        CreateGroupPage_hwnd,
        (HMENU)2005,
        hInstance,
        NULL);

    InputTitle_hwnd = CreateWindowExW(
        WS_EX_CLIENTEDGE,
        L"EDIT",
        NULL,
        WS_VISIBLE | WS_CHILD | ES_AUTOHSCROLL | WS_BORDER,
        45,
        140,
        500,
        30,
        CreateGroupPage_hwnd,
        (HMENU)2006,
        hInstance,
        NULL);

    CreateWindowExW(
        0,
        L"BUTTON",
        L"뒤로가기",
        WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        50,
        30,
        100,
        35,
        CreateGroupPage_hwnd,
        (HMENU)2007,
        hInstance,
        NULL);

    CreateWindowExW(
        0,
        L"STATIC",
        L"제목",
        WS_CHILD | WS_VISIBLE | SS_LEFT,
        45,
        115,
        70,
        20,
        CreateGroupPage_hwnd,
        (HMENU)2008,
        hInstance,
        NULL);

    CreateWindowExW(
        0,
        L"STATIC",
        L"참여자",
        WS_CHILD | WS_VISIBLE | SS_CENTER,
        30,
        220,
        70,
        20,
        CreateGroupPage_hwnd,
        NULL,
        hInstance,
        NULL);

    return CreateGroupPage_hwnd;
}

HWND EventRegisterPage(HINSTANCE hInstance, HWND parent) { // 이벤트 등록 페이지 함수
    HWND EventRegisterPage_hwnd = CreatePageWindow(hInstance, parent);

    HWND MemberListPanel_hwnd = CreateScrollPanel(hInstance, EventRegisterPage_hwnd, 6020, 400, 250);

    MemberListContent_hwnd = CreateWindowExW(
        0,
        L"STATIC",
        NULL,
        WS_CHILD | WS_VISIBLE,
        0,
        0,
        600,
        6020,
        MemberListPanel_hwnd,
        NULL,
        hInstance,
        NULL);

    CreateWindowExW(
        WS_EX_CLIENTEDGE,
        L"EDIT",
        NULL,
        WS_VISIBLE | WS_CHILD | ES_AUTOHSCROLL | WS_BORDER,
        50,
        110,
        350,
        30,
        EventRegisterPage_hwnd,
        (HMENU)3001,
        hInstance,
        NULL);

    CreateWindowExW(
        WS_EX_CLIENTEDGE,
        L"EDIT",
        NULL,
        WS_VISIBLE | WS_CHILD | ES_AUTOHSCROLL | WS_BORDER | ES_NUMBER,
        50,
        190,
        350,
        30,
        EventRegisterPage_hwnd,
        (HMENU)3002,
        hInstance,
        NULL);

    Payer_hwnd = CreateWindowExW(
        WS_EX_CLIENTEDGE,
        L"COMBOBOX",
        NULL,
        WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST | WS_VSCROLL | WS_BORDER,
        50,
        270,
        330,
        200,
        EventRegisterPage_hwnd,
        NULL,
        hInstance,
        NULL);

    HWND DiscountType_hwnd = CreateWindowExW(
        WS_EX_CLIENTEDGE,
        L"COMBOBOX",
        NULL,
        WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST | WS_VSCROLL | WS_BORDER,
        50,
        690,
        110,
        100,
        EventRegisterPage_hwnd,
        (HMENU)3011,
        hInstance,
        NULL);

    SendMessageW(DiscountType_hwnd, CB_ADDSTRING, 0, (LPARAM)L"정액(원)");
    SendMessageW(DiscountType_hwnd, CB_ADDSTRING, 0, (LPARAM)L"정률(%)");
    SendMessageW(DiscountType_hwnd, CB_SETCURSEL, 0, 0);

    CreateWindowExW(
        WS_EX_CLIENTEDGE,
        L"EDIT",
        NULL,
        WS_VISIBLE | WS_CHILD | ES_AUTOHSCROLL | WS_BORDER | ES_NUMBER,
        170,
        690,
        180,
        25,
        EventRegisterPage_hwnd,
        (HMENU)3012,
        hInstance,
        NULL);

    CreateWindowExW(
        0,
        L"BUTTON",
        L"등록",
        WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        530,
        690,
        100,
        35,
        EventRegisterPage_hwnd,
        (HMENU)3003,
        hInstance,
        NULL);

    CreateWindowExW(
        0,
        L"BUTTON",
        L"삭제",
        WS_CHILD | BS_PUSHBUTTON,
        420,
        690,
        100,
        35,
        EventRegisterPage_hwnd,
        (HMENU)3010,
        hInstance,
        NULL);

    CreateWindowExW(
        0,
        L"BUTTON",
        L"뒤로가기",
        WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        50,
        30,
        100,
        35,
        EventRegisterPage_hwnd,
        (HMENU)3004,
        hInstance,
        NULL);

    CreateWindowExW(
        0,
        L"BUTTON",
        NULL,
        WS_VISIBLE | WS_CHILD | BS_AUTOCHECKBOX,
        600,
        375,
        15,
        15,
        EventRegisterPage_hwnd,
        (HMENU)3005,
        hInstance,
        NULL);

    CreateWindowExW(
        0,
        L"STATIC",
        L"제목",
        WS_CHILD | WS_VISIBLE | SS_LEFT,
        60,
        90,
        70,
        20,
        EventRegisterPage_hwnd,
        NULL,
        hInstance,
        NULL);

    CreateWindowExW(
        0,
        L"STATIC",
        L"지출 금액",
        WS_CHILD | WS_VISIBLE | SS_LEFT,
        60,
        170,
        70,
        20,
        EventRegisterPage_hwnd,
        (HMENU)3009,
        hInstance,
        NULL);

    CreateWindowExW(
        0,
        L"STATIC",
        L"대표 결제자",
        WS_CHILD | WS_VISIBLE | SS_LEFT,
        60,
        250,
        100,
        20,
        EventRegisterPage_hwnd,
        NULL,
        hInstance,
        NULL);

    CreateWindowExW(
        0,
        L"STATIC",
        L"자동 분배",
        WS_CHILD | WS_VISIBLE | SS_LEFT,
        520,
        374,
        70,
        20,
        EventRegisterPage_hwnd,
        NULL,
        hInstance,
        NULL);

    CreateWindowExW(
        0,
        L"STATIC",
        L"할인",
        WS_CHILD | WS_VISIBLE | SS_LEFT,
        60,
        670,
        70,
        20,
        EventRegisterPage_hwnd,
        NULL,
        hInstance,
        NULL);

    return EventRegisterPage_hwnd;
}

HWND GroupManagePage(HINSTANCE hInstance, HWND parent) { // 그룹 관리 페이지
    wchar_t member_count_text[32];
    wchar_t total_spending[20];

    swprintf_s(member_count_text, 32, L"멤버 수: %d명", member_count);

    HWND GroupManagePage_hwnd = CreatePageWindow(hInstance, parent);
    HWND EventListPanel_hwnd = CreateScrollPanel(hInstance, GroupManagePage_hwnd, 6020, 300, 350);

    EventListContent_hwnd = CreateWindowExW(
        0,
        L"EventContent_Class",
        NULL,
        WS_CHILD | WS_VISIBLE,
        0,
        0,
        600,
        6020,
        EventListPanel_hwnd,
        NULL,
        hInstance,
        NULL);

    CreateWindowExW(
        0,
        L"BUTTON",
        L"멤버 관리",
        WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        500,
        195,
        120,
        35,
        GroupManagePage_hwnd,
        (HMENU)4001,
        hInstance,
        NULL);

    CreateWindowExW(
        0,
        L"BUTTON",
        L"새 지출 등록",
        WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        500,
        240,
        120,
        35,
        GroupManagePage_hwnd,
        (HMENU)4002,
        hInstance,
        NULL);

    CreateWindowExW(
        0,
        L"BUTTON",
        L"정산",
        WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        500,
        150,
        120,
        35,
        GroupManagePage_hwnd,
        (HMENU)4003,
        hInstance,
        NULL);

    CreateWindowExW(
        0,
        L"BUTTON",
        L"저장",
        WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        530,
        690,
        100,
        35,
        GroupManagePage_hwnd,
        (HMENU)4004,
        hInstance,
        NULL);

    CreateWindowExW(
        0,
        L"BUTTON",
        L"뒤로가기",
        WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        50,
        30,
        100,
        35,
        GroupManagePage_hwnd,
        (HMENU)4005,
        hInstance,
        NULL);

    member_count_hwnd = CreateWindowExW(
        0,
        L"STATIC",
        NULL,
        WS_CHILD | WS_VISIBLE | SS_LEFT,
        50,
        200,
        90,
        20,
        GroupManagePage_hwnd,
        NULL,
        hInstance,
        NULL);

    SetWindowTextW(member_count_hwnd, member_count_text);

    return GroupManagePage_hwnd;
}

HWND SettlementPage(HINSTANCE hInstance, HWND parent) { //정산 페이지
    HWND SettlementPage_hwnd = CreatePageWindow(hInstance, parent);
    HWND TransferPanel_hwnd = CreateScrollPanel(hInstance, SettlementPage_hwnd, 6020, 350, 350);

    TransferContent_hwnd = CreateWindowExW(
        0,
        L"STATIC",
        NULL,
        WS_CHILD | WS_VISIBLE,
        0,
        0,
        600,
        6020,
        TransferPanel_hwnd,
        NULL,
        hInstance,
        NULL);

    CreateWindowExW(
        0,
        L"BUTTON",
        L"뒤로가기",
        WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        50,
        30,
        100,
        35,
        SettlementPage_hwnd,
        (HMENU)5001,
        hInstance,
        NULL);

    return SettlementPage_hwnd;
}

void UpdateMemberCount(void) { // 멤버 수 갱신 함수(중복 호출이 필요해서 분리)
    wchar_t member_count_text[32];
    swprintf_s(member_count_text, 32, L"멤버 수: %d명", member_count);

    SetWindowTextW(member_count_hwnd, member_count_text);
}

void LoadPayer(void) { // 대표 결제자 드롭다운으로 전체 멤버 목록 불러오기
    wchar_t name[NAME_LEN];

    for (int i = 0; i < member_count; i++) {
        MultiByteToWideChar(CP_UTF8, 0, members[i], -1, name, NAME_LEN);

        SendMessageW(Payer_hwnd, CB_ADDSTRING, 0, (LPARAM)name);
    }
}

int SubmitEvent(void) { // 지출 등록 입력값 검증 및 create_event / update_event 호출
    if (editing_event_idx == -1 && event_count >= MAX_EVENTS) {
        MessageBoxW(main_hwnd, L"지출 내역을 더 이상 추가할 수 없습니다.", L"등록 오류",
                    MB_OK | MB_ICONWARNING);
        return 0;
    }

    HWND title_hwnd = GetDlgItem(EventRegisterPage_hwnd, 3001);
    int title_len = GetWindowTextLengthW(title_hwnd);
    if (title_len == 0) {
        MessageBoxW(main_hwnd, L"제목을 입력해주세요.", L"입력 오류",
                    MB_OK | MB_ICONWARNING);
        return 0;
    }
    if (title_len >= TITLE_LEN) {
        MessageBoxW(main_hwnd, L"제목이 너무 깁니다.", L"입력 오류",
                    MB_OK | MB_ICONWARNING);
        return 0;
    }

    wchar_t wtitle[TITLE_LEN];
    char title[TITLE_LEN];
    GetWindowTextW(title_hwnd, wtitle, TITLE_LEN);
    int utf8_bytes = WideCharToMultiByte(CP_UTF8, 0, wtitle, -1, NULL, 0, NULL, NULL);
    if (utf8_bytes == 0 || utf8_bytes > TITLE_LEN) {
        MessageBoxW(main_hwnd, L"제목이 너무 깁니다.", L"입력 오류",
                    MB_OK | MB_ICONWARNING);
        return 0;
    }
    WideCharToMultiByte(CP_UTF8, 0, wtitle, -1, title, TITLE_LEN, NULL, NULL);

    int payer = (int)SendMessageW(Payer_hwnd, CB_GETCURSEL, 0, 0);
    if (payer == CB_ERR || payer < 0 || payer >= member_count) {
        MessageBoxW(main_hwnd, L"대표 결제자를 선택해주세요.", L"입력 오류",
                    MB_OK | MB_ICONWARNING);
        return 0;
    }

    int members_idx[MAX_MEMBERS];
    int costs[MAX_MEMBERS] = {0};
    int checks = 0;

    int is_auto = (SendMessageW(GetDlgItem(EventRegisterPage_hwnd, 3005), BM_GETCHECK, 0, 0) == BST_CHECKED);

    if (is_auto) {
        BOOL total_ok = FALSE;
        int total = (int)GetDlgItemInt(EventRegisterPage_hwnd, 3002, &total_ok, FALSE);
        if (!total_ok || total <= 0) {
            MessageBoxW(main_hwnd, L"지출 금액을 올바르게 입력해주세요.", L"입력 오류",
                        MB_OK | MB_ICONWARNING);
            return 0;
        }

        for (int i = 0; i < member_count; i++) {
            if (SendMessageW(GetDlgItem(Contributor[i], 3006), BM_GETCHECK, 0, 0) == BST_CHECKED) {
                members_idx[checks] = i;
                checks++;
            }
        }

        if (checks == 0) {
            MessageBoxW(main_hwnd, L"참여자를 1명 이상 선택해주세요.", L"입력 오류",
                        MB_OK | MB_ICONWARNING);
            return 0;
        }

        if (equalSplit(total, checks, costs, 1) != 0) {
            MessageBoxW(main_hwnd, L"금액 자동 분배에 실패하였습니다.", L"분배 오류",
                        MB_OK | MB_ICONWARNING);
            return 0;
        }
    } else {
        for (int i = 0; i < member_count; i++) {
            if (SendMessageW(GetDlgItem(Contributor[i], 3006), BM_GETCHECK, 0, 0) == BST_CHECKED) {
                BOOL cost_ok = FALSE;
                int cost = (int)GetDlgItemInt(Contributor[i], 3007, &cost_ok, FALSE);
                if (!cost_ok || cost < 0) {
                    MessageBoxW(main_hwnd, L"체크된 참여자의 개별 금액을 올바르게 입력해주세요.", L"입력 오류",
                                MB_OK | MB_ICONWARNING);
                    return 0;
                }
                members_idx[checks] = i;
                costs[checks] = cost;
                checks++;
            }
        }

        if (checks == 0) {
            MessageBoxW(main_hwnd, L"참여자를 1명 이상 선택해주세요.", L"입력 오류",
                        MB_OK | MB_ICONWARNING);
            return 0;
        }
    }

    HWND discount_val_hwnd = GetDlgItem(EventRegisterPage_hwnd, 3012);
    if (GetWindowTextLengthW(discount_val_hwnd) > 0) {
        BOOL discount_ok = FALSE;
        int discount_value = (int)GetDlgItemInt(EventRegisterPage_hwnd, 3012, &discount_ok, FALSE);
        if (!discount_ok || discount_value < 0) {
            MessageBoxW(main_hwnd, L"할인 값을 올바르게 입력해주세요.", L"입력 오류",
                        MB_OK | MB_ICONWARNING);
            return 0;
        }

        if (discount_value > 0) {
            int discount_sel = (int)SendMessageW(GetDlgItem(EventRegisterPage_hwnd, 3011), CB_GETCURSEL, 0, 0);
            int discount_type = 0;
            if (discount_sel == 0) {
                discount_type = 1; // 정액 할인
            } else if (discount_sel == 1) {
                discount_type = 2; // 정률 할인
            } else {
                MessageBoxW(main_hwnd, L"할인 방식을 선택해주세요.", L"입력 오류",
                            MB_OK | MB_ICONWARNING);
                return 0;
            }

            if (discount_type == 2 && discount_value > 100) {
                MessageBoxW(main_hwnd, L"정률 할인은 100% 이하로 입력해주세요.", L"입력 오류",
                            MB_OK | MB_ICONWARNING);
                return 0;
            }

            if (totalDiscount(costs, checks, discount_type, discount_value) != 0) {
                if (discount_type == 1) {
                    MessageBoxW(main_hwnd, L"할인 금액은 총 지출 금액 이하로 입력해주세요.", L"입력 오류",
                                MB_OK | MB_ICONWARNING);
                } else {
                    MessageBoxW(main_hwnd, L"할인을 적용할 수 없습니다. 지출 금액을 확인해주세요.", L"입력 오류",
                                MB_OK | MB_ICONWARNING);
                }
                return 0;
            }
        }
    }

    if (editing_event_idx == -1) {
        if (!create_event(title, payer, members_idx, checks, costs)) {
            MessageBoxW(main_hwnd, L"지출 등록에 실패하였습니다.", L"등록 오류",
                        MB_OK | MB_ICONWARNING);
            return 0;
        }
    } else {
        if (!update_event(editing_event_idx, title, payer, members_idx, checks, costs)) {
            MessageBoxW(main_hwnd, L"지출 수정에 실패하였습니다.", L"수정 오류",
                        MB_OK | MB_ICONWARNING);
            return 0;
        }
    }

    return 1;
}

void UpdateCostInputState(void) { // 자동 분배 체크 여부에 따라 전체 금액(3002, 3009) / 개별 금액(3007, 3008) 표시 전환
    int is_auto = (SendMessageW(GetDlgItem(EventRegisterPage_hwnd, 3005), BM_GETCHECK, 0, 0) == BST_CHECKED);

    if (is_auto) {
        ShowWindow(GetDlgItem(EventRegisterPage_hwnd, 3002), SW_SHOW);
        ShowWindow(GetDlgItem(EventRegisterPage_hwnd, 3009), SW_SHOW);

        for (int i = 0; i < member_count; i++) {
            ShowWindow(GetDlgItem(Contributor[i], 3007), SW_HIDE);
            ShowWindow(GetDlgItem(Contributor[i], 3008), SW_HIDE);
        }
    } else {
        ShowWindow(GetDlgItem(EventRegisterPage_hwnd, 3002), SW_HIDE);
        ShowWindow(GetDlgItem(EventRegisterPage_hwnd, 3009), SW_HIDE);

        for (int i = 0; i < member_count; i++) {
            ShowWindow(GetDlgItem(Contributor[i], 3007), SW_SHOW);
            ShowWindow(GetDlgItem(Contributor[i], 3008), SW_SHOW);
        }
    }
}

void LoadEventToForm(int idx) { // 기존 이벤트 내용을 지출 등록 폼에 채우기
    wchar_t wtitle[TITLE_LEN];
    wchar_t cost_text[20];

    MultiByteToWideChar(CP_UTF8, 0, events[idx].title, -1, wtitle, TITLE_LEN);
    SetWindowTextW(GetDlgItem(EventRegisterPage_hwnd, 3001), wtitle);
    SendMessageW(Payer_hwnd, CB_SETCURSEL, events[idx].payer, 0);

    for (int i = 0; i < member_count; i++) {
        if (events[idx].participants[i] == 1) {
            SendMessageW(GetDlgItem(Contributor[i], 3006), BM_SETCHECK, BST_CHECKED, 0);
            swprintf_s(cost_text, 20, L"%d", events[idx].costs[i]);
            SetWindowTextW(GetDlgItem(Contributor[i], 3007), cost_text);
        }
    }

    SetWindowTextW(GetDlgItem(EventRegisterPage_hwnd, 3003), L"저장");
    ShowWindow(GetDlgItem(EventRegisterPage_hwnd, 3010), SW_SHOW);
}

int IsMemberInEvents(int member_idx) { // 이벤트 결제자 또는 참여자로 등록된 멤버인지 확인
    for (int i = 0; i < event_count; i++) {
        if (events[i].payer == member_idx || events[i].participants[member_idx] == 1) {
            return 1;
        }
    }

    return 0;
}

void LoadExistingMembers(HINSTANCE hInstance, HWND parent) { // 멤버 관리 페이지에 기존 멤버 불러오기
    wchar_t name[NAME_LEN];

    for (int i = 0; i < member_count; i++) {
        HWND new_item = AddMemberList(hInstance, parent);
        if (new_item != NULL) {
            MultiByteToWideChar(CP_UTF8, 0, members[i], -1, name, NAME_LEN);
            SetWindowTextW(GetDlgItem(new_item, 2004), name);
            Member[Member_index] = new_item;
            Member_origin[Member_index] = i;
            ShowWindow(Member[Member_index], SW_SHOW);
            Member_index++;
        }
    }
}

int SaveMemberChanges(HWND Member[]) { // 멤버 관리 변경사항(수정/삭제/추가) 일괄 반영
    wchar_t tmp[NAME_LEN];
    char utf8_name[NAME_LEN];

    if (Member_index == 0) {
        MessageBoxW(main_hwnd, L"멤버가 없습니다.", L"저장 오류",
                    MB_OK | MB_ICONWARNING);
        return 0;
    }

    for (int i = 0; i < Member_index; i++) {
        if (GetWindowTextLengthW(GetDlgItem(Member[i], 2004)) == 0) {
            MessageBoxW(main_hwnd, L"이름을 입력해주세요.", L"입력 오류",
                        MB_OK | MB_ICONWARNING);
            return 0;
        } else if (GetWindowTextLengthW(GetDlgItem(Member[i], 2004)) >= NAME_LEN) {
            MessageBoxW(main_hwnd, L"입력 범위를 초과하였습니다.", L"입력 오류",
                        MB_OK | MB_ICONWARNING);
            return 0;
        }

        GetWindowTextW(GetDlgItem(Member[i], 2004), tmp, NAME_LEN);
        int utf8_bytes = WideCharToMultiByte(CP_UTF8, 0, tmp, -1, NULL, 0, NULL, NULL);
        if (utf8_bytes == 0 || utf8_bytes > NAME_LEN) {
            MessageBoxW(main_hwnd, L"한글 이름이 너무 깁니다.", L"입력 오류",
                        MB_OK | MB_ICONWARNING);
            return 0;
        }
    }

    int orig_count = member_count;
    int kept[MAX_MEMBERS] = { 0 };

    for (int i = 0; i < Member_index; i++) {
        if (Member_origin[i] >= 0) {
            GetWindowTextW(GetDlgItem(Member[i], 2004), tmp, NAME_LEN);
            WideCharToMultiByte(CP_UTF8, 0, tmp, -1, utf8_name, NAME_LEN, NULL, NULL);
            if (!update_member(Member_origin[i], utf8_name)) {
                MessageBoxW(main_hwnd, L"멤버 수정에 실패하였습니다.", L"수정 오류",
                            MB_OK | MB_ICONWARNING);
                return 0;
            }
            kept[Member_origin[i]] = 1;
        }
    }

    for (int k = orig_count - 1; k >= 0; k--) {
        if (kept[k] == 0) {
            if (!delete_member(k)) {
                MessageBoxW(main_hwnd, L"이벤트 내에 있어 삭제가 불가능합니다.", L"삭제 오류",
                            MB_OK | MB_ICONWARNING);
                return 0;
            }
        }
    }

    for (int i = 0; i < Member_index; i++) {
        if (Member_origin[i] == -1) {
            GetWindowTextW(GetDlgItem(Member[i], 2004), tmp, NAME_LEN);
            WideCharToMultiByte(CP_UTF8, 0, tmp, -1, utf8_name, NAME_LEN, NULL, NULL);
            if (!add_member(utf8_name)) {
                MessageBoxW(main_hwnd, L"멤버 추가에 실패하였습니다.", L"등록 오류",
                            MB_OK | MB_ICONWARNING);
                return 0;
            }
        }
    }

    return 1;
}

int TitleSave(void) {
    wchar_t title[TITLE_LEN];
    int titlelen = GetWindowTextLengthW(InputTitle_hwnd);

    if (titlelen == 0) {
        MessageBoxW(main_hwnd, L"제목을 입력해주세요.", L"입력 오류",
            MB_OK | MB_ICONWARNING);

        return 0;
    }

    else if (titlelen >= TITLE_LEN) {
        MessageBoxW(main_hwnd, L"입력 범위를 초과하였습니다.", L"입력 오류",
            MB_OK | MB_ICONWARNING);

        return 0;
    }

    else {
        GetWindowTextW(InputTitle_hwnd, title, TITLE_LEN + 4);
        WideCharToMultiByte(CP_UTF8, 0, title, -1, filename, sizeof(filename), NULL, NULL);
        strcat_s(filename, sizeof(filename), ".txt");
    }

    return 1;
}

void ResetMemory(void) { //메모리 초기화 함수
    memset(Member, 0, sizeof(Member));
    memset(Member_origin, 0, sizeof(Member_origin));
    memset(Contributor, 0, sizeof(Contributor));
    memset(EventList, 0, sizeof(EventList));
    memset(TransferList, 0, sizeof(TransferList));
    memset(filename, 0, sizeof(filename));

    Member_index = 0;
    transfer_count = 0;  //main.c 내의 전역 변수 초기화
    editing_event_idx = -1;
    is_member_edit_mode = 0;
    
    memset(members, 0, sizeof(members));
    memset(events, 0, sizeof(events));
    event_count = 0;
    member_count = 0;  //헤더의 전역 변수 초기화
}