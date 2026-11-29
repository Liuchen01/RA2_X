using UnityEngine;
using UnityEngine.EventSystems;
using UnityEngine.UI;

namespace RA2X.UI
{
    /// <summary>按钮悬停：底色轻微提亮，模拟原型的 hover 反馈。</summary>
    public class ButtonHover : MonoBehaviour, IPointerEnterHandler, IPointerExitHandler
    {
        private Image _image;
        private Color _base;
        private Color _hover;
        private bool _active;

        public void Configure(Image image, bool ghost)
        {
            _image = image;
            if (_image == null) return;

            _base = _image.color;
            _hover = ghost
                ? MenuTheme.Alpha(MenuTheme.Accent, 0.12f)
                : MenuTheme.Alpha(MenuTheme.Accent, 0.30f);
        }

        public void OnPointerEnter(PointerEventData eventData)
        {
            _active = true;
            if (_image != null) _image.color = _hover;
        }

        public void OnPointerExit(PointerEventData eventData)
        {
            _active = false;
            if (_image != null) _image.color = _base;
        }

        private void OnDisable()
        {
            if (_image != null && _active) _image.color = _base;
            _active = false;
        }
    }
}
