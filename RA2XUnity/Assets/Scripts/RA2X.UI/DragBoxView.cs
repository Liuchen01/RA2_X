using RA2X.Battle;
using UnityEngine;

namespace RA2X.UI
{
    /// <summary>在屏幕空间绘制拖框矩形。挂在 HUD Canvas 下的一个 Image 上。</summary>
    [RequireComponent(typeof(RectTransform))]
    public class DragBoxView : MonoBehaviour
    {
        [SerializeField] private SelectionSystem selection;
        private RectTransform _rt;
        private UnityEngine.UI.Image _image;

        public void SetSelection(SelectionSystem s) => selection = s;

        private void Awake()
        {
            _rt = GetComponent<RectTransform>();
            _image = GetComponent<UnityEngine.UI.Image>();
            if (_image != null)
            {
                _image.color = new Color(0.91f, 0.64f, 0.24f, 0.18f);
                _image.raycastTarget = false;
            }
            gameObject.SetActive(false);
        }

        private void Update()
        {
            if (selection == null || _rt == null) return;
            if (!selection.IsDragging)
            {
                if (gameObject.activeSelf) gameObject.SetActive(false);
                return;
            }

            if (!gameObject.activeSelf) gameObject.SetActive(true);
            Rect r = selection.DragRect;
            _rt.position = new Vector3(r.xMin, r.yMin, 0f);
            _rt.sizeDelta = new Vector2(r.width, r.height);
        }
    }
}
