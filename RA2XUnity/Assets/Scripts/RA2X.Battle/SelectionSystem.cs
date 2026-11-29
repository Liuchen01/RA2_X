using RA2X.Core;
using RA2X.Data;
using UnityEngine;

namespace RA2X.Battle
{
    /// <summary>
    /// 选择系统：左键单选、长按拖框多选，只允许选中己方单位。
    /// 使用旧 Input API 会在 Active Input Handling = New 时抛异常，
    /// 因此这里用 Input System 的 Mouse.current 直接读取，避免绑定 Action Asset 的额外配置。
    /// </summary>
    public class SelectionSystem : MonoBehaviour
    {
        [SerializeField] private BattleDirector director;
        [SerializeField] private float dragThreshold = 8f;

        private readonly System.Collections.Generic.List<UnitController> _selected =
            new System.Collections.Generic.List<UnitController>();

        private Vector2 _pressPos;
        private bool _dragging;

        public System.Collections.Generic.IReadOnlyList<UnitController> Selected => _selected;
        public bool IsDragging => _dragging;
        public Rect DragRect { get; private set; }

        public void SetDirector(BattleDirector d) => director = d;

        private void Update()
        {
            var mouse = UnityEngine.InputSystem.Mouse.current;
            if (mouse == null) return;

            bool overUi = UnityEngine.EventSystems.EventSystem.current != null &&
                          UnityEngine.EventSystems.EventSystem.current.IsPointerOverGameObject();

            if (mouse.leftButton.wasPressedThisFrame && !overUi)
            {
                _pressPos = mouse.position.ReadValue();
                _dragging = false;
            }

            if (mouse.leftButton.isPressed && !overUi)
            {
                Vector2 now = mouse.position.ReadValue();
                if (!_dragging && Vector2.Distance(now, _pressPos) > dragThreshold)
                {
                    _dragging = true;
                }
                if (_dragging)
                {
                    DragRect = BuildRect(_pressPos, now);
                }
            }

            if (mouse.leftButton.wasReleasedThisFrame && !overUi)
            {
                Vector2 now = mouse.position.ReadValue();
                if (_dragging)
                {
                    SelectInRect(BuildRect(_pressPos, now));
                }
                else
                {
                    SelectSingle(now);
                }
                _dragging = false;
                NotifySelection();
            }
        }

        private static Rect BuildRect(Vector2 a, Vector2 b)
        {
            float xMin = Mathf.Min(a.x, b.x);
            float yMin = Mathf.Min(a.y, b.y);
            return new Rect(xMin, yMin, Mathf.Abs(a.x - b.x), Mathf.Abs(a.y - b.y));
        }

        private void SelectSingle(Vector2 screenPos)
        {
            _selected.Clear();
            var cam = Camera.main;
            if (cam == null || director == null) return;

            Ray ray = cam.ScreenPointToRay(screenPos);
            RaycastHit hit;
            if (Physics.Raycast(ray, out hit, 500f))
            {
                var unit = hit.collider.GetComponentInParent<UnitController>();
                if (unit != null && unit.IsAlive && unit.faction == director.Config.playerFaction)
                {
                    _selected.Add(unit);
                }
            }
        }

        private void SelectInRect(Rect screenRect)
        {
            _selected.Clear();
            var cam = Camera.main;
            if (cam == null || director == null) return;

            foreach (var unit in director.PlayerUnits)
            {
                if (unit == null || !unit.IsAlive) continue;
                Vector3 sp = cam.WorldToScreenPoint(unit.transform.position);
                if (sp.z < 0f) continue;
                if (screenRect.Contains(new Vector2(sp.x, sp.y)))
                {
                    _selected.Add(unit);
                }
            }
        }

        private void NotifySelection()
        {
            EventBus.Publish(new SelectionChangedEvent
            {
                selectedCount = _selected.Count,
                primaryName = _selected.Count > 0 && _selected[0].definition != null
                    ? _selected[0].definition.displayName
                    : string.Empty
            });
        }

        public void ClearSelection()
        {
            _selected.Clear();
            NotifySelection();
        }
    }
}
