# 奶龙专属牌卡面与重复素材替换

> 2026-12-27。奶龙 26 张专属牌（不含通用打击/防御）的卡面总览：
> `Docs/design/design-milk-cards.png`

## 重复素材检查

检查 26 张专属牌的卡图源文件后，发现两组源图重复：

- `惊鸿一瞥`（glance）与 `发泄`（tantrum）使用同一张 `h-sperling-horrified` 图；
- `义愤填膺`（indignation）与 `光辉`（brilliance）使用同一张 `the-angel-of-death` 图。

用户补充的 6 张奶龙名画风素材已用于替换以下 6 张牌：

| 卡牌 | 新素材 |
| --- | --- |
| 惊鸿一瞥 | 拿破仑翻越阿尔卑斯山（奶龙版） |
| 发泄 | 马拉之死（奶龙版） |
| 义愤填膺 | 圣徒/光环（奶龙版） |
| 光辉 | 加冕典礼（奶龙版） |
| 祈祷 | 蒙娜丽莎（奶龙版） |
| 沉思 | 构成主义/思考（奶龙版） |

替换后 26 张专属牌的源图没有任何重复。

## 相关文件

- 卡面：`Resources/art/cards/full/<id>.png`
- 裁切原图：`Resources/art/cards/<id>.jpg`
- 总览图：`Docs/design/design-milk-cards.png`
