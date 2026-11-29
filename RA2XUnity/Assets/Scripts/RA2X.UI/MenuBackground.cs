using UnityEngine;
using UnityEngine.UI;

namespace RA2X.UI
{
    /// <summary>
    /// 程序化菜单背景，还原 asset/index.html 的叠层结构：
    /// 底色渐变 → 暖色光晕 ×2 → 战术网格 → 暗角 → 雷达同心圆 + 十字 + 扫描 → 扫描线。
    /// 全部用 UGUI 图元与程序化贴图实现，不依赖 Shader 资源，避免打包被剥离。
    /// </summary>
    public class MenuBackground : MonoBehaviour
    {
        private RectTransform _root;
        private RectTransform _radarRoot;
        private RectTransform _sweep;
        private float _sweepAngle;
        private RectTransform _gridRoot;
        private float _gridOffset;

        public void Build(Transform parent)
        {
            _root = CreateRect("Background", parent);
            Fill(_root);

            // 1. 底色：竖向三段渐变（用 1px 高贴图拉伸）
            var bg = CreateImage("BgGradient", _root, MakeVerticalGradient(
                MenuTheme.Bg, MenuTheme.BgCenter, MenuTheme.Bg));
            Fill(bg.rectTransform);

            // 2. 暖色光晕：右上与左下两团径向渐变
            var glowA = CreateImage("GlowA", _root, MakeRadialGlow(MenuTheme.Alpha(MenuTheme.Accent, 0.10f)));
            Anchor(glowA.rectTransform, new Vector2(1f, 1f), new Vector2(-120f, 140f), new Vector2(1400f, 1400f));

            var glowB = CreateImage("GlowB", _root, MakeRadialGlow(MenuTheme.Alpha(MenuTheme.Accent, 0.07f)));
            Anchor(glowB.rectTransform, new Vector2(0f, 0f), new Vector2(120f, -140f), new Vector2(1200f, 1200f));

            // 3. 战术网格：64px 方格，金色低透明
            var grid = CreateImage("TacticalGrid", _root, MakeGrid(64, MenuTheme.Alpha(MenuTheme.Accent, 0.085f)));
            Fill(grid.rectTransform);
            grid.rectTransform.sizeDelta = new Vector2(0f, 0f);
            _gridRoot = grid.rectTransform;

            // 4. 暗角：中心透明、边缘压暗（必须在雷达之前）
            var vignette = CreateImage("Vignette", _root, MakeVignette());
            Fill(vignette.rectTransform);

            // 5. 雷达：三层同心圆 + 十字 + 扫描锥
            _radarRoot = CreateRect("Radar", _root);
            _radarRoot.anchorMin = _radarRoot.anchorMax = new Vector2(0.66f, 0.44f);
            _radarRoot.pivot = new Vector2(0.5f, 0.5f);
            _radarRoot.sizeDelta = new Vector2(880f, 880f);

            CreateRing("Ring1", _radarRoot, 1.00f, MenuTheme.Alpha(MenuTheme.Accent, 0.13f), 2f);
            CreateRing("Ring2", _radarRoot, 0.84f, MenuTheme.Alpha(MenuTheme.Accent, 0.10f), 2f);
            CreateRing("Ring3", _radarRoot, 0.68f, MenuTheme.Alpha(MenuTheme.Accent, 0.095f), 2f);

            // 十字线
            var crossH = CreateImage("CrossH", _radarRoot, null);
            crossH.color = MenuTheme.Alpha(MenuTheme.Accent, 0.07f);
            crossH.rectTransform.anchorMin = new Vector2(0f, 0.5f);
            crossH.rectTransform.anchorMax = new Vector2(1f, 0.5f);
            crossH.rectTransform.sizeDelta = new Vector2(0f, 1f);
            crossH.rectTransform.anchoredPosition = Vector2.zero;

            var crossV = CreateImage("CrossV", _radarRoot, null);
            crossV.color = MenuTheme.Alpha(MenuTheme.Accent, 0.07f);
            crossV.rectTransform.anchorMin = new Vector2(0.5f, 0f);
            crossV.rectTransform.anchorMax = new Vector2(0.5f, 1f);
            crossV.rectTransform.sizeDelta = new Vector2(1f, 0f);
            crossV.rectTransform.anchoredPosition = Vector2.zero;

            // 扫描锥
            var sweepImg = CreateImage("Sweep", _radarRoot, MakeSweepCone());
            Fill(sweepImg.rectTransform);
            _sweep = sweepImg.rectTransform;

            // 6. 扫描线：3px 周期横向暗线
            var scan = CreateImage("Scanlines", _root, MakeScanlines(3, 0.10f));
            Fill(scan.rectTransform);
        }

        private void Update()
        {
            // 雷达扫描：9 秒一圈
            if (_sweep != null)
            {
                _sweepAngle -= (360f / 9f) * Time.unscaledDeltaTime;
                if (_sweepAngle <= -360f) _sweepAngle += 360f;
                _sweep.localRotation = Quaternion.Euler(0f, 0f, _sweepAngle);
            }

            // 战术网格缓慢漂移
            if (_gridRoot != null)
            {
                _gridOffset += 6f * Time.unscaledDeltaTime;
                if (_gridOffset > 64f) _gridOffset -= 64f;
                var mat = _gridRoot.GetComponent<Image>();
                if (mat != null && mat.material != null && mat.material.mainTexture != null)
                {
                    mat.material.mainTextureOffset = new Vector2(_gridOffset / 64f, _gridOffset / 64f);
                }
            }
        }

        // ---------- 贴图生成 ----------

        /// <summary>竖向三段渐变：0% 顶色 → 50% 中色 → 100% 底色。</summary>
        private static Texture2D MakeVerticalGradient(Color top, Color mid, Color bottom)
        {
            const int h = 128;
            var tex = new Texture2D(1, h, TextureFormat.RGBA32, false);
            tex.wrapMode = TextureWrapMode.Clamp;
            for (int y = 0; y < h; y++)
            {
                float t = y / (float)(h - 1);          // 0 = 底部
                Color c = t < 0.5f
                    ? Color.Lerp(bottom, mid, t / 0.5f)
                    : Color.Lerp(mid, top, (t - 0.5f) / 0.5f);
                tex.SetPixel(0, y, c);
            }
            tex.Apply();
            return tex;
        }

        /// <summary>径向渐变：中心实、边缘透明。</summary>
        private static Texture2D MakeRadialGlow(Color color)
        {
            const int size = 128;
            var tex = new Texture2D(size, size, TextureFormat.RGBA32, false);
            tex.wrapMode = TextureWrapMode.Clamp;
            float half = size / 2f;
            for (int y = 0; y < size; y++)
            {
                for (int x = 0; x < size; x++)
                {
                    float dx = (x - half) / half;
                    float dy = (y - half) / half;
                    float d = Mathf.Sqrt(dx * dx + dy * dy);
                    float a = Mathf.Clamp01(1f - d);
                    a = a * a;   // 平方衰减，更柔和
                    tex.SetPixel(x, y, new Color(color.r, color.g, color.b, color.a * a));
                }
            }
            tex.Apply();
            return tex;
        }

        /// <summary>64px 方格网。</summary>
        private static Texture2D MakeGrid(int cell, Color line)
        {
            var tex = new Texture2D(cell, cell, TextureFormat.RGBA32, false);
            tex.wrapMode = TextureWrapMode.Repeat;
            for (int y = 0; y < cell; y++)
            {
                for (int x = 0; x < cell; x++)
                {
                    bool onLine = x == 0 || y == 0;
                    tex.SetPixel(x, y, onLine ? line : Color.clear);
                }
            }
            tex.Apply();
            return tex;
        }

        /// <summary>径向暗角：中心透明，边缘压暗。</summary>
        private static Texture2D MakeVignette()
        {
            const int size = 128;
            var tex = new Texture2D(size, size, TextureFormat.RGBA32, false);
            tex.wrapMode = TextureWrapMode.Clamp;
            float half = size / 2f;
            for (int y = 0; y < size; y++)
            {
                for (int x = 0; x < size; x++)
                {
                    float dx = (x - half) / half;
                    float dy = (y - half) / half;
                    float d = Mathf.Sqrt(dx * dx + dy * dy) / 1.414f;
                    float a = Mathf.Clamp01((d - 0.45f) / 0.55f) * 0.85f;
                    tex.SetPixel(x, y, new Color(0f, 0f, 0f, a));
                }
            }
            tex.Apply();
            return tex;
        }

        /// <summary>扫描锥：62° 扇形光带。</summary>
        private static Texture2D MakeSweepCone()
        {
            const int size = 256;
            var tex = new Texture2D(size, size, TextureFormat.RGBA32, false);
            tex.wrapMode = TextureWrapMode.Clamp;
            float half = size / 2f;
            const float coneDeg = 62f;
            for (int y = 0; y < size; y++)
            {
                for (int x = 0; x < size; x++)
                {
                    float dx = x - half;
                    float dy = y - half;
                    float d = Mathf.Sqrt(dx * dx + dy * dy) / half;
                    if (d > 1f)
                    {
                        tex.SetPixel(x, y, Color.clear);
                        continue;
                    }
                    float ang = Mathf.Atan2(dy, dx) * Mathf.Rad2Deg;  // -180..180
                    if (ang < 0f) ang += 360f;                        // 0..360
                    // 锥形位于 0..coneDeg，末端渐隐
                    float a = 0f;
                    if (ang <= coneDeg)
                    {
                        float t = 1f - (ang / coneDeg);
                        a = Mathf.Lerp(0.02f, 0.20f, t);
                    }
                    a *= Mathf.Clamp01(1f - d);
                    tex.SetPixel(x, y, new Color(MenuTheme.Accent.r, MenuTheme.Accent.g, MenuTheme.Accent.b, a));
                }
            }
            tex.Apply();
            return tex;
        }

        /// <summary>横向扫描线：period 像素一条暗线。</summary>
        private static Texture2D MakeScanlines(int period, float alpha)
        {
            var tex = new Texture2D(1, period, TextureFormat.RGBA32, false);
            tex.wrapMode = TextureWrapMode.Repeat;
            for (int y = 0; y < period; y++)
            {
                tex.SetPixel(0, y, y == 0 ? new Color(0f, 0f, 0f, alpha) : Color.clear);
            }
            tex.Apply();
            return tex;
        }

        // ---------- 构建辅助 ----------

        private static RectTransform CreateRect(string name, Transform parent)
        {
            var go = new GameObject(name, typeof(RectTransform));
            go.transform.SetParent(parent, false);
            return go.GetComponent<RectTransform>();
        }

        private static Image CreateImage(string name, Transform parent, Texture2D tex)
        {
            var go = new GameObject(name, typeof(RectTransform));
            go.transform.SetParent(parent, false);
            var img = go.AddComponent<Image>();
            img.raycastTarget = false;
            if (tex != null)
            {
                img.sprite = Sprite.Create(tex, new Rect(0, 0, tex.width, tex.height),
                    new Vector2(0.5f, 0.5f), 100f);
                img.type = Image.Type.Simple;
            }
            return img;
        }

        /// <summary>用四个 Image 拼出圆环边框（不依赖圆环贴图）。</summary>
        private static void CreateRing(string name, RectTransform parent, float scale, Color color, float thickness)
        {
            var ring = CreateRect(name, parent);
            ring.anchorMin = ring.anchorMax = new Vector2(0.5f, 0.5f);
            ring.pivot = new Vector2(0.5f, 0.5f);
            ring.sizeDelta = parent.sizeDelta * scale;

            var tex = MakeCircleOutline(256, thickness / (parent.sizeDelta.x * scale / 2f));
            var img = CreateImage(name + "_Img", ring, tex);
            Fill(img.rectTransform);
            img.color = color;
        }

        /// <summary>圆形描边贴图。</summary>
        private static Texture2D MakeCircleOutline(int size, float thicknessRatio)
        {
            var tex = new Texture2D(size, size, TextureFormat.RGBA32, false);
            tex.wrapMode = TextureWrapMode.Clamp;
            float half = size / 2f;
            float outer = half - 1f;
            float inner = outer * (1f - Mathf.Clamp(thicknessRatio * 2f, 0.02f, 0.5f));
            for (int y = 0; y < size; y++)
            {
                for (int x = 0; x < size; x++)
                {
                    float dx = x - half + 0.5f;
                    float dy = y - half + 0.5f;
                    float d = Mathf.Sqrt(dx * dx + dy * dy);
                    float a = (d <= outer && d >= inner) ? 1f : 0f;
                    tex.SetPixel(x, y, new Color(1f, 1f, 1f, a));
                }
            }
            tex.Apply();
            return tex;
        }

        private static void Fill(RectTransform rt)
        {
            rt.anchorMin = Vector2.zero;
            rt.anchorMax = Vector2.one;
            rt.offsetMin = Vector2.zero;
            rt.offsetMax = Vector2.zero;
        }

        private static void Anchor(RectTransform rt, Vector2 anchor, Vector2 pos, Vector2 size)
        {
            rt.anchorMin = rt.anchorMax = anchor;
            rt.pivot = anchor;
            rt.anchoredPosition = pos;
            rt.sizeDelta = size;
        }
    }
}
