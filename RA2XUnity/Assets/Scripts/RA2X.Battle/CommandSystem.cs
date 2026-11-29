using UnityEngine;

namespace RA2X.Battle
{
    /// <summary>
    /// 命令系统：左键点空地移动、点敌人攻击。右键取消当前选择（P0 无建筑放置）。
    /// 与 SelectionSystem 分开，是因为两者都要判 UI 命中，职责不同。
    /// </summary>
    public class CommandSystem : MonoBehaviour
    {
        [SerializeField] private BattleDirector director;
        [SerializeField] private SelectionSystem selection;

        public void SetRefs(BattleDirector d, SelectionSystem s)
        {
            director = d;
            selection = s;
        }

        private void Update()
        {
            var mouse = UnityEngine.InputSystem.Mouse.current;
            if (mouse == null || selection == null || director == null) return;
            if (!mouse.leftButton.wasPressedThisFrame) return;

            // 拖框起始的这次按下不当作下令
            if (selection.IsDragging) return;

            bool overUi = UnityEngine.EventSystems.EventSystem.current != null &&
                          UnityEngine.EventSystems.EventSystem.current.IsPointerOverGameObject();
            if (overUi) return;
            if (selection.Selected.Count == 0) return;

            var cam = Camera.main;
            if (cam == null) return;

            Ray ray = cam.ScreenPointToRay(mouse.position.ReadValue());
            RaycastHit hit;
            if (!Physics.Raycast(ray, out hit, 500f)) return;

            var enemy = hit.collider.GetComponentInParent<UnitController>();
            Vector3 point = hit.point;

            foreach (var unit in selection.Selected)
            {
                if (unit == null || !unit.IsAlive) continue;
                if (enemy != null && enemy.IsAlive && enemy.faction != unit.faction)
                {
                    unit.target = enemy;
                    unit.moveDestination = enemy.transform.position;
                }
                else
                {
                    unit.target = null;
                    unit.moveDestination = point;
                }
            }
        }
    }
}
