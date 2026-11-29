using UnityEngine;
using UnityEngine.EventSystems;
using UnityEngine.UI;

namespace RA2X.UI
{
    /// <summary>
    /// 菜单项键盘/鼠标统一交互。挂到每个菜单项上，负责：
    /// 1. 鼠标悬停高亮（金条 + 文字变亮 + 右移）
    /// 2. 键盘上下键切换焦点、回车触发
    /// 3. 点击触发
    /// 这样即使鼠标模拟点击在某些环境不稳定，也能用键盘完成操作。
    /// </summary>
    public class MenuItemView : MonoBehaviour, IPointerEnterHandler, IPointerExitHandler, ISelectHandler, IDeselectHandler
    {
        private RectTransform _rect;
        private Image _bar;
        private Text _cn;
        private Text _en;
        private float _shift;

        private Vector2 _basePos;
        private Color _cnBase;
        private Color _enBase;
        private float _current;
        private bool _hovered;
        private bool _selected;

        public void Configure(RectTransform rect, Image bar, Text cn, Text en, float shift)
        {
            _rect = rect;
            _bar = bar;
            _cn = cn;
            _en = en;
            _shift = shift;

            if (_rect != null) _basePos = _rect.anchoredPosition;
            if (_cn != null) _cnBase = _cn.color;
            if (_en != null) _enBase = _en.color;

            Apply(false);
        }

        public void OnPointerEnter(PointerEventData eventData)
        {
            _hovered = true;
            Apply(true);
        }

        public void OnPointerExit(PointerEventData eventData)
        {
            _hovered = false;
            Apply(_selected);
        }

        public void OnSelect(BaseEventData eventData)
        {
            _selected = true;
            Apply(true);
        }

        public void OnDeselect(BaseEventData eventData)
        {
            _selected = false;
            Apply(_hovered);
        }

        private void Apply(bool active)
        {
            if (_bar != null) _bar.color = active ? MenuTheme.Accent : Color.clear;
            if (_cn != null) _cn.color = active ? MenuTheme.TextBright : _cnBase;
            if (_en != null) _en.color = active ? MenuTheme.Accent : _enBase;
        }

        private void Update()
        {
            if (_rect == null) return;
            float goal = (_hovered || _selected) ? _shift : 0f;
            _current = Mathf.Lerp(_current, goal, 12f * Time.unscaledDeltaTime);
            _rect.anchoredPosition = new Vector2(_basePos.x + _current, _basePos.y);
        }
    }
}
