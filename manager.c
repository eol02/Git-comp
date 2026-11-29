#include "common.h"

char members[MAX_MEMBERS][NAME_LEN]; // 전체 멤버
struct Event events[MAX_EVENTS]; // 이벤트 구조체 배열
int event_count = 0; // 만든 이벤트 개수
int member_count = 0; // 전체 인원 수

/* --------------- EVENT --------------- */

int create_event(char title[], int payer, int members_idx[], int checks, int costs[]) {
    if (event_count < 0 || event_count >= MAX_EVENTS) {
        return 0;
    }
    if (title == NULL || title[0] == '\0' || strlen(title) >= TITLE_LEN) {
        return 0;
    }
    if (payer < 0 || payer >= member_count || members_idx == NULL || costs == NULL || checks <= 0 || checks > member_count) {
        return 0;
    }
    for (int i = 0; i < checks; i++) {
        if (members_idx[i] < 0 || members_idx[i] >= member_count || costs[i] < 0) {
            return 0;
        }
    }

    int idx = event_count++;
    if (!update_event(idx, title, payer, members_idx, checks, costs)) {
        event_count--;
        return 0;
    }

    return 1;
}

int update_event(int idx, char title[], int payer, int members_idx[], int checks, int costs[]) {
    if (idx < 0 || idx >= event_count) {
        return 0;
    }
    if (title == NULL || title[0] == '\0' || strlen(title) >= TITLE_LEN) {
        return 0;
    }
    if (payer < 0 || payer >= member_count || members_idx == NULL || costs == NULL || checks <= 0 || checks > member_count) {
        return 0;
    }
    for (int i = 0; i < checks; i++) {
        if (members_idx[i] < 0 || members_idx[i] >= member_count || costs[i] < 0) {
            return 0;
        }
    }

    // 기존 이벤트의 참여자 및 금액 배열 초기화
    memset(events[idx].participants, 0, sizeof(events[idx].participants));
    memset(events[idx].costs, 0, sizeof(events[idx].costs));

    strcpy(events[idx].title, title);
    events[idx].payer = payer;

    // 체크된 멤버의 참여 여부(1:참여)와 금액 갱신
    for (int i = 0; i < checks; i++) {
        int m_idx = members_idx[i];
        events[idx].participants[m_idx] = 1;
        events[idx].costs[m_idx] = costs[i];
    }

    return 1;
}

int delete_event(int idx) {
    if (idx < 0 || idx >= event_count) {
        return 0;
    }

    // 삭제한 위치 뒤의 이벤트들을 한 칸씩 앞으로 이동
    for (int i = idx; i < event_count - 1; i++) {
        events[i] = events[i + 1];
    }

    // 이동 후 마지막 인덱스에 남은 잔여 데이터 초기화
    memset(&events[event_count - 1], 0, sizeof(events[event_count - 1]));
    event_count--;

    return 1;
}

/* --------------- MEMBER --------------- */

int add_member(char name[]) {
    if (member_count < 0 || member_count >= MAX_MEMBERS) {
        return 0;
    }
    if (name == NULL || name[0] == '\0' || strlen(name) >= NAME_LEN) {
        return 0;
    }

    int idx = member_count++;
    strcpy(members[idx], name);

    return 1;
}

int update_member(int idx, char name[]) {
    if (idx < 0 || idx >= member_count) {
        return 0;
    }
    if (name == NULL || name[0] == '\0' || strlen(name) >= NAME_LEN) {
        return 0;
    }

    strcpy(members[idx], name);

    return 1;
}

int delete_member(int idx) {
    if (idx < 0 || idx >= member_count) {
        return 0;
    }

    // 결제자로 등록된 이벤트에서는 삭제 불가
    for (int i = 0; i < event_count; i++) {
        if (events[i].payer == idx) {
            return 0;
        }
    }

    // 뒤에 있던 멤버들 인덱스를 한 칸씩 앞으로 당김
    for (int i = idx; i < member_count - 1; i++) {
        strcpy(members[i], members[i + 1]);

        for (int j = 0; j < event_count; j++) {
            events[j].participants[i] = events[j].participants[i + 1];
            events[j].costs[i] = events[j].costs[i + 1];
        }
    }

    // 결제자 인덱스 조정
    for (int j = 0; j < event_count; j++) {
        if (events[j].payer > idx) {
            events[j].payer--;
        }
    }

    // 이동 후 마지막 인덱스에 남은 잔여 데이터 초기화
    memset(members[member_count - 1], 0, sizeof(members[member_count - 1]));
    for (int j = 0; j < event_count; j++) {
        events[j].participants[member_count - 1] = 0;
        events[j].costs[member_count - 1] = 0;
    }

    member_count--;

    return 1;
}
