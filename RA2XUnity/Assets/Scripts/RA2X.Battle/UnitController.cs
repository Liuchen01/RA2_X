using RA2X.Core;
using RA2X.Data;
using UnityEngine;

namespace RA2X.Battle
{
    /// <summary>
    /// 可战斗单位。移动、索敌、开火、死亡。
    /// 索敌与移动由 BattleDirector 集中式 Tick 驱动，本类不写 Update，
    /// 避免单位数量多时逐单位 Update 造成 CPU 峰值。
    /// </summary>
    public class UnitController : MonoBehaviour
    {
        [Header("运行时状态")]
        public FactionId faction;
        public AssetDefinition definition;
        public int currentHp;
        public int maxHp;

        [Tooltip("攻击目标；为 null 表示无目标")]
        public UnitController target;

        [Tooltip("移动目的地；为 null 表示原地")]
        public Vector3? moveDestination;

        private float _fireCooldown;
        private Renderer[] _renderers;
        private static readonly int ColorId = Shader.PropertyToID("_Color");
        private static readonly int BaseColorId = Shader.PropertyToID("_BaseColor");

        public bool IsAlive => currentHp > 0;
        public bool CanAttack => definition != null && definition.CanAttack;

        /// <summary>由 BattleDirector 生成单位后调用。</summary>
        public void Initialize(AssetDefinition def, FactionId owner, Color battleColor)
        {
            definition = def;
            faction = owner;
            maxHp = def != null && def.hitPoints > 0 ? def.hitPoints : 100;
            currentHp = maxHp;
            _fireCooldown = 0f;
            ApplyColor(battleColor);
            name = def != null ? $"{def.code}_{owner}" : $"Unit_{owner}";
        }

        private void ApplyColor(Color color)
        {
            // 打包后 MaterialPropertyBlock 对某些 shader 不生效（表现为品红），
            // 因此直接给每个 renderer 换一个使用可用 shader 的材质。
            var shader = Shader.Find("Standard");
            if (shader == null) shader = Shader.Find("Sprites/Default");
            if (shader == null) shader = Shader.Find("Unlit/Color");

            _renderers = GetComponentsInChildren<Renderer>(true);
            foreach (var r in _renderers)
            {
                if (r == null) continue;
                if (shader != null)
                {
                    r.material = new Material(shader) { color = color };
                }
                else
                {
                    var block = new MaterialPropertyBlock();
                    r.GetPropertyBlock(block);
                    block.SetColor(ColorId, color);
                    block.SetColor(BaseColorId, color);
                    r.SetPropertyBlock(block);
                }
            }
        }

        /// <summary>集中式 Tick：移动 → 索敌 → 开火。dt 由导演按固定步长传入。</summary>
        public void Tick(float dt, UnitController[] enemies, float searchRadius)
        {
            if (!IsAlive) return;

            if (target != null && (!target.IsAlive || IsOutOfRange(target)))
            {
                if (!target.IsAlive) target = null;
            }

            if (target == null && CanAttack)
            {
                target = FindNearestEnemy(enemies, searchRadius);
            }

            if (target != null && CanAttack)
            {
                float dist = FlatDistance(transform.position, target.transform.position);
                if (dist <= definition.range)
                {
                    moveDestination = null;
                    TryFire(dt);
                    return;
                }
                // 射程外先接近
                moveDestination = target.transform.position;
            }

            Move(dt);
        }

        private void TryFire(float dt)
        {
            _fireCooldown -= dt;
            if (_fireCooldown > 0f) return;
            _fireCooldown = definition.fireInterval > 0f ? definition.fireInterval : 1f;
            if (target == null) return;
            target.TakeDamage(definition.damage);
        }

        private void Move(float dt)
        {
            if (!moveDestination.HasValue) return;
            if (definition == null || definition.moveSpeed <= 0f) return;

            Vector3 dest = moveDestination.Value;
            dest.y = transform.position.y;
            Vector3 delta = dest - transform.position;
            float dist = delta.magnitude;
            if (dist <= 0.05f)
            {
                moveDestination = null;
                return;
            }
            float step = definition.moveSpeed * dt;
            if (step >= dist)
            {
                transform.position = dest;
                moveDestination = null;
                return;
            }
            Vector3 dir = delta / dist;
            transform.position += dir * step;
            if (dir.sqrMagnitude > 0.0001f)
            {
                transform.rotation = Quaternion.LookRotation(dir, Vector3.up);
            }
        }

        public void TakeDamage(int amount)
        {
            if (!IsAlive) return;
            currentHp -= Mathf.Max(0, amount);
            if (currentHp <= 0)
            {
                currentHp = 0;
                OnDied();
            }
        }

        private void OnDied()
        {
            // 死亡表现：压扁并禁用，P0 不做特效
            transform.localScale = new Vector3(transform.localScale.x, 0.1f, transform.localScale.z);
            gameObject.SetActive(false);
        }

        private UnitController FindNearestEnemy(UnitController[] enemies, float searchRadius)
        {
            UnitController best = null;
            float bestDist = searchRadius;
            Vector3 self = transform.position;
            foreach (var e in enemies)
            {
                if (e == null || !e.IsAlive || e.faction == faction) continue;
                float d = FlatDistance(self, e.transform.position);
                if (d < bestDist)
                {
                    bestDist = d;
                    best = e;
                }
            }
            return best;
        }

        private bool IsOutOfRange(UnitController other)
        {
            if (definition == null) return true;
            return FlatDistance(transform.position, other.transform.position) > definition.range;
        }

        private static float FlatDistance(Vector3 a, Vector3 b)
        {
            a.y = 0f;
            b.y = 0f;
            return Vector3.Distance(a, b);
        }
    }
}
