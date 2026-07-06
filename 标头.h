#ifndef LOC_TRIE_H
#define LOC_TRIE_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#define MAX_STR_LEN 64
#define SUGGEST_LIMIT 10

// 不可变地点字符串封装：仅初始化赋值，禁止修改
typedef struct LocationWord {
    char _word[MAX_STR_LEN];  // 私有存储，外部不可直接修改
    char root_char;           // 首字符根标识
} LocationWord;

// Trie节点 邻接表：子节点链表
typedef struct TrieNode {
    char ch;
    struct TrieNode* child_head; // 邻接表头
    struct TrieNode* next_sib;   // 兄弟节点链表
    LocationWord* word;         // 叶子绑定地点，存入后只读
} TrieNode;

// 历史库：记录词条搜索频次
typedef struct HistoryItem {
    LocationWord* loc;
    int freq;
    struct HistoryItem* next;
} HistoryItem;

// 前缀树根池（首字符映射根节点）
typedef struct TrieRootPool {
    TrieNode* roots[128]; // ASCII字符根
} TrieRootPool;

// 全局管理对象
typedef struct LocManager {
    TrieRootPool trie;
    HistoryItem* history_head;
} LocManager;

// 提示返回结构
typedef struct SuggestResult {
    LocationWord* list[SUGGEST_LIMIT];
    int count;
    bool has_more;
    bool need_reinput;
} SuggestResult;

// ========== 对外API ==========
// 创建地点对象（不可修改）
LocationWord* loc_create(const char* name);
// 释放地点
void loc_free(LocationWord* loc);
// 获取地点字符串（只读，返回const）
const char* loc_get_str(const LocationWord* loc);
char loc_get_root(const LocationWord* loc);

// 管理器初始化销毁
LocManager* loc_mgr_create();
void loc_mgr_destroy(LocManager* mgr);

// 插入地点到前缀树
void loc_trie_insert(LocManager* mgr, LocationWord* loc);

// 获取智能提示
SuggestResult loc_get_suggest(LocManager* mgr, const char* input);

// 用户选中词条，更新历史频次（唯一入库入口）
void loc_select_word(LocManager* mgr, LocationWord* loc);

#endif#pragma once
