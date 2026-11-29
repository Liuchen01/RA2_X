using UnityEngine;
using UnityEngine.EventSystems;
using UnityEngine.UI;

namespace RA2X.UI
{
    /// <summary>
    /// 菜单项悬停：整体右移 8px，左侧金色竖条显现，文字变亮。
    /// 对应原型 .menu-item:hover 的三处变化。
    /// </summary>
    public class MenuHoverShift : MonoBehaviour, IPointerEnterHandler, IPointerExitHandler
    {
        private RectTransform _target;
        private Image _bar;
        private Text _cn;
        private Text _en;
        private float _shift;

        private Vector2 _basePos;
        private Color _cnBase;
        private Color _enBase;
        private float _current;

        public void Configure(RectTransform target, Image bar, Text cn, Text en, float shift)
        {
            _target = target;
            _bar = bar;
            _cn = cn;
            _en = en;
            _shift = shift;

            if (_target != null) _basePos = _target.anchoredPosition;
            if (_cn != null) _cnBase = _cn.color;
            if (_en != null) _enBase = _en.color;

            if (_bar != null) _bar.color = Color.clear;
        }

        public void OnPointerEnter(PointerEventData eventData)
        {
            if (_bar != null) _bar.color = MenuTheme.Accent;
            if (_cn != null) _cn.color = MenuTheme.TextBright;
            if (_en != null) _en.color = MenuTheme.Accent;
        }

        public void OnPointerExit(PointerEventData eventData)
        {
            if (_bar != null) _bar.color = Color.clear;
            if (_cn != null) _cn.color = _cnBase;
            if (_en != null) _en.color = _enBase;
        }

        private void Update()
        {
            if (_target == null) return;
            // 平滑插值到目标位移
            float goal = _bar != null && _bar.color.a > 0.01f ? _shift : 0f;
            _current = Mathf.Lerp(_current, goal, 12f * Time.unscaledDeltaTime);
            _target.anchoredPosition = new Vector2(_basePos.x + _current, _basePos.y);
        }
    }
}
