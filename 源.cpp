#include "loc_trie.h"

// ====================== LocationWord 不可变字符串实现 ======================
LocationWord* loc_create(const char* name) {
    if (!name || strlen(name) == 0 || strlen(name) >= MAX_STR_LEN)
        return NULL;
    LocationWord* loc = (LocationWord*)malloc(sizeof(LocationWord));
    strcpy(loc->_word, name);
    loc->root_char = name[0];
    return loc;
}

void loc_free(LocationWord* loc) {
    if (loc) free(loc);
}

// 只读接口，返回const char*，外部无法修改内部字符串
const char* loc_get_str(const LocationWord* loc) {
    return loc ? (const char*)loc->_word : NULL;
}

char loc_get_root(const LocationWord* loc) {
    return loc ? loc->root_char : 0;
}

// ====================== Trie 邻接表底层工具 ======================
static TrieNode* trie_node_create(char c) {
    TrieNode* n = (TrieNode*)malloc(sizeof(TrieNode));
    n->ch = c;
    n->child_head = NULL;
    n->next_sib = NULL;
    n->word = NULL;
    return n;
}

// 查找子节点
static TrieNode* trie_get_child(TrieNode* parent, char c) {
    TrieNode* p = parent->child_head;
    while (p) {
        if (p->ch == c) return p;
        p = p->next_sib;
    }
    return NULL;
}

// 添加子节点（邻接链表）
static TrieNode* trie_add_child(TrieNode* parent, char c) {
    TrieNode* exist = trie_get_child(parent, c);
    if (exist) return exist;
    TrieNode* new_node = trie_node_create(c);
    new_node->next_sib = parent->child_head;
    parent->child_head = new_node;
    return new_node;
}

// DFS收集所有叶子地点
static void trie_dfs_collect(TrieNode* node, LocationWord** buf, int* idx, int cap) {
    if (!node || *idx >= cap) return;
    if (node->word) buf[(*idx)++] = node->word;
    TrieNode* p = node->child_head;
    while (p) {
        trie_dfs_collect(p, buf, idx, cap);
        p = p->next_sib;
    }
}

// 精准前缀匹配
static int trie_prefix_search(TrieRootPool* pool, const char* input, LocationWord** out, int cap) {
    memset(out, 0, sizeof(LocationWord*) * cap);
    int idx = 0;
    char root_c = input[0];
    TrieNode* root = pool->roots[(unsigned char)root_c];
    if (!root) return 0;

    TrieNode* curr = root;
    for (int i = 1; input[i] != '\0'; i++) {
        curr = trie_get_child(curr, input[i]);
        if (!curr) return 0;
    }
    trie_dfs_collect(curr, out, &idx, cap);
    return idx;
}

// 获取同一根下全部词条
static int trie_get_same_root(TrieRootPool* pool, char root_c, LocationWord** out, int cap) {
    memset(out, 0, sizeof(LocationWord*) * cap);
    int idx = 0;
    TrieNode* root = pool->roots[(unsigned char)root_c];
    if (!root) return 0;
    trie_dfs_collect(root, out, &idx, cap);
    return idx;
}

// 遍历全部根节点，收集所有词条
static int trie_get_all(TrieRootPool* pool, LocationWord** out, int cap) {
    memset(out, 0, sizeof(LocationWord*) * cap);
    int idx = 0;
    for (int i = 0; i < 128; i++) {
        if (pool->roots[i])
            trie_dfs_collect(pool->roots[i], out, &idx, cap);
        if (idx >= cap) break;
    }
    return idx;
}

// ====================== 历史库操作 ======================
static HistoryItem* hist_find(HistoryItem* head, LocationWord* loc) {
    HistoryItem* p = head;
    while (p) {
        if (strcmp(loc_get_str(p->loc), loc_get_str(loc)) == 0)
            return p;
        p = p->next;
    }
    return NULL;
}

// 用户选中词条，频次+1，唯一入库逻辑
void loc_select_word(LocManager* mgr, LocationWord* loc) {
    if (!mgr || !loc) return;
    HistoryItem* hit = hist_find(mgr->history_head, loc);
    if (hit) {
        hit->freq++;
        return;
    }
    // 新建历史记录
    HistoryItem* new_hit = (HistoryItem*)malloc(sizeof(HistoryItem));
    new_hit->loc = loc;
    new_hit->freq = 1;
    new_hit->next = mgr->history_head;
    mgr->history_head = new_hit;
}

// 获取词条频次
static int hist_get_freq(HistoryItem* head, LocationWord* loc) {
    HistoryItem* hit = hist_find(head, loc);
    return hit ? hit->freq : 0;
}

// 按频次降序排序地点数组
static void sort_by_freq(HistoryItem* hist, LocationWord** arr, int cnt) {
    for (int i = 0; i < cnt - 1; i++) {
        for (int j = 0; j < cnt - i - 1; j++) {
            int f1 = hist_get_freq(hist, arr[j]);
            int f2 = hist_get_freq(hist, arr[j + 1]);
            if (f1 < f2) {
                LocationWord* tmp = arr[j];
                arr[j] = arr[j + 1];
                arr[j + 1] = tmp;
            }
        }
    }
}

// 过滤：至少包含输入一个字符
static int filter_has_same_char(const char* input, LocationWord** src, int src_cnt, LocationWord** dst, int cap) {
    int idx = 0;
    char set[128] = { 0 };
    for (int i = 0; input[i]; i++) set[(unsigned char)input[i]] = 1;

    for (int i = 0; i < src_cnt; i++) {
        const char* s = loc_get_str(src[i]);
        bool ok = false;
        for (int j = 0; s[j]; j++) {
            if (set[(unsigned char)s[j]]) {
                ok = true;
                break;
            }
        }
        if (ok && idx < cap) dst[idx++] = src[i];
    }
    return idx;
}

// ====================== 核心匹配逻辑 ======================
static SuggestResult build_suggest(LocManager* mgr, const char* input) {
    SuggestResult res = { 0 };
    LocationWord* buf[SUGGEST_LIMIT] = { 0 };
    int cnt;

    // 层级1：精准前缀匹配
    cnt = trie_prefix_search(&mgr->trie, input, buf, SUGGEST_LIMIT);
    if (cnt > 0) {
        sort_by_freq(mgr->history_head, buf, cnt);
        memcpy(res.list, buf, sizeof(LocationWord*) * cnt);
        res.count = cnt;
        res.has_more = true;
        return res;
    }

    // 层级2：同根全部近似词条
    if (input[0] != '\0') {
        LocationWord* same_root_buf[SUGGEST_LIMIT] = { 0 };
        int same_cnt = trie_get_same_root(&mgr->trie, input[0], same_root_buf, SUGGEST_LIMIT);
        cnt = filter_has_same_char(input, same_root_buf, same_cnt, buf, SUGGEST_LIMIT);
        if (cnt > 0) {
            sort_by_freq(mgr->history_head, buf, cnt);
            memcpy(res.list, buf, sizeof(LocationWord*) * cnt);
            res.count = cnt;
            res.has_more = true;
            return res;
        }
    }

    // 层级3：更多选项 遍历全库词条
    LocationWord* all_buf[SUGGEST_LIMIT] = { 0 };
    int all_cnt = trie_get_all(&mgr->trie, all_buf, SUGGEST_LIMIT);
    cnt = filter_has_same_char(input, all_buf, all_cnt, buf, SUGGEST_LIMIT);
    if (cnt > 0) {
        sort_by_freq(mgr->history_head, buf, cnt);
        memcpy(res.list, buf, sizeof(LocationWord*) * cnt);
        res.count = cnt;
        res.has_more = true;
        return res;
    }

    // 层级4：深度回退缩短字符串递归匹配
    int len = strlen(input);
    char short_in[MAX_STR_LEN];
    for (int cut = 1; cut < len; cut++) {
        strncpy(short_in, input, len - cut);
        short_in[len - cut] = '\0';
        SuggestResult sub = build_suggest(mgr, short_in);
        if (sub.count > 0) return sub;
    }

    // 无任何匹配，提示重新输入
    res.need_reinput = true;
    res.has_more = false;
    return res;
}

SuggestResult loc_get_suggest(LocManager* mgr, const char* input) {
    if (!mgr || !input) {
        SuggestResult empty = { 0 };
        empty.need_reinput = true;
        return empty;
    }
    return build_suggest(mgr, input);
}

// ====================== Trie插入 ======================
void loc_trie_insert(LocManager* mgr, LocationWord* loc) {
    if (!mgr || !loc) return;
    const char* s = loc_get_str(loc);
    char root_c = loc_get_root(loc);
    unsigned char ridx = (unsigned char)root_c;
    if (!mgr->trie.roots[ridx])
        mgr->trie.roots[ridx] = trie_node_create(root_c);

    TrieNode* curr = mgr->trie.roots[ridx];
    for (int i = 1; s[i] != '\0'; i++) {
        curr = trie_add_child(curr, s[i]);
    }
    curr->word = loc; // 叶子绑定不可变地点对象
}

// ====================== 管理器初始化销毁 ======================
LocManager* loc_mgr_create() {
    LocManager* mgr = (LocManager*)malloc(sizeof(LocManager));
    memset(mgr, 0, sizeof(LocManager));
    return mgr;
}

static void trie_free_node(TrieNode* node) {
    if (!node) return;
    TrieNode* p = node->child_head;
    while (p) {
        TrieNode* next = p->next_sib;
        trie_free_node(p);
        p = next;
    }
    free(node);
}

static void hist_free(HistoryItem* head) {
    HistoryItem* p = head;
    while (p) {
        HistoryItem* next = p->next;
        free(p);
        p = next;
    }
}

void loc_mgr_destroy(LocManager* mgr) {
    if (!mgr) return;
    // 释放所有Trie根节点
    for (int i = 0; i < 128; i++)
        trie_free_node(mgr->trie.roots[i]);
    // 释放历史链表
    hist_free(mgr->history_head);
    free(mgr);
}