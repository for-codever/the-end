#include "loc_trie.h"

int main() {
    LocManager* mgr = loc_mgr_create();

    // 创建不可修改地点
    LocationWord* l1 = loc_create("北京天安门");
    LocationWord* l2 = loc_create("北京故宫");
    LocationWord* l3 = loc_create("北京华联超市");
    LocationWord* l4 = loc_create("成都天府广场");
    LocationWord* l5 = loc_create("成都沃尔玛");

    // 插入前缀树
    loc_trie_insert(mgr, l1);
    loc_trie_insert(mgr, l2);
    loc_trie_insert(mgr, l3);
    loc_trie_insert(mgr, l4);
    loc_trie_insert(mgr, l5);

    // 模拟用户选中故宫，频次提升
    loc_select_word(mgr, l2);
    loc_select_word(mgr, l2);

    // 查询输入"北京"
    SuggestResult res = loc_get_suggest(mgr, "北京");
    printf("输入【北京】提示列表：\n");
    for (int i = 0; i < res.count; i++) {
        printf(" - %s\n", loc_get_str(res.list[i]));
    }

    // 无匹配输入
    SuggestResult res2 = loc_get_suggest(mgr, "重庆动物园");
    if (res2.need_reinput)
        printf("无匹配，请重新输入\n");

    // 释放资源
    loc_free(l1); loc_free(l2); loc_free(l3); loc_free(l4); loc_free(l5);
    loc_mgr_destroy(mgr);
    return 0;
}