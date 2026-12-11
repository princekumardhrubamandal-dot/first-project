package com.zeronex.engine

import android.annotation.SuppressLint
import android.app.ActivityManager
import android.content.Context
import android.opengl.GLSurfaceView
import android.os.Bundle
import android.os.SystemClock
import android.view.MotionEvent
import android.webkit.JavascriptInterface
import android.webkit.WebView
import android.webkit.WebViewClient
import android.widget.LinearLayout
import androidx.appcompat.app.AppCompatActivity
import java.util.concurrent.CountDownLatch
import java.util.concurrent.TimeUnit
import javax.microedition.khronos.egl.EGLConfig
import javax.microedition.khronos.opengles.GL10

class MainActivity : AppCompatActivity() {

    private lateinit var glView: GLSurfaceView
    private lateinit var webView: WebView
    private lateinit var storage: ProjectStorage
    private var lastFrameMs: Long = 0L
    private var lastHudUpdateMs: Long = 0L

    @SuppressLint("SetJavaScriptEnabled", "ClickableViewAccessibility")
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        storage = ProjectStorage(this)

        val am = getSystemService(Context.ACTIVITY_SERVICE) as ActivityManager
        val memInfo = ActivityManager.MemoryInfo()
        am.getMemoryInfo(memInfo)
        val isLowRam = am.isLowRamDevice || memInfo.totalMem <= 3_800_000_000L

        val root = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setBackgroundColor(0xFF0A0F18.toInt())
        }

        glView = GLSurfaceView(this).apply {
            setEGLContextClientVersion(3)
            preserveEGLContextOnPause = true
            setRenderer(object : GLSurfaceView.Renderer {
                override fun onSurfaceCreated(gl: GL10?, config: EGLConfig?) {
                    NativeEngine.nativeInit(isLowRam)
                    lastFrameMs = SystemClock.elapsedRealtime()
                }

                override fun onSurfaceChanged(gl: GL10?, width: Int, height: Int) {
                    NativeEngine.nativeResize(width, height)
                }

                override fun onDrawFrame(gl: GL10?) {
                    val now = SystemClock.elapsedRealtime()
                    val dt = ((now - lastFrameMs).coerceIn(1L, 50L)) / 1000.0f
                    lastFrameMs = now
                    val statusJson = NativeEngine.nativeStep(dt)

                    if (now - lastHudUpdateMs >= 200L) {
                        lastHudUpdateMs = now
                        runOnUiThread {
                            webView.evaluateJavascript("window.onEngineStatus && window.onEngineStatus($statusJson);", null)
                        }
                    }
                }
            })
            setOnTouchListener { _, event ->
                val action = event.actionMasked
                val x = event.x
                val y = event.y
                queueEvent { NativeEngine.nativeTouch(action, x, y) }
                true
            }
        }

        webView = WebView(this).apply {
            settings.javaScriptEnabled = true
            settings.domStorageEnabled = true
            settings.allowFileAccess = true
            webViewClient = WebViewClient()
            addJavascriptInterface(EditorBridge(), "ZeroNexBridge")
            loadUrl("file:///android_asset/editor/index.html")
        }

        // Split touch layout: Native 60 FPS GL Viewport on top (45%), Touch Editor Drawer below (55%)
        root.addView(glView, LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, 0, 0.45f))
        root.addView(webView, LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, 0, 0.55f))
        setContentView(root)
    }

    inner class EditorBridge {
        @JavascriptInterface
        fun dispatchEngine(cmdJson: String): String {
            var result = "{\"ok\":false,\"error\":\"Timeout\"}"
            val latch = CountDownLatch(1)
            glView.queueEvent {
                result = NativeEngine.nativeDispatchJson(cmdJson)
                latch.countDown()
            }
            latch.await(1500, TimeUnit.MILLISECONDS)
            return result
        }

        @JavascriptInterface
        fun setViewportRatio(ratioPercent: Int) {
            val clamped = ratioPercent.coerceIn(15, 85) / 100f
            runOnUiThread {
                (glView.layoutParams as LinearLayout.LayoutParams).weight = clamped
                (webView.layoutParams as LinearLayout.LayoutParams).weight = 1f - clamped
                glView.requestLayout()
                webView.requestLayout()
            }
        }

        @JavascriptInterface
        fun listProjects(): String = storage.listProjects()

        @JavascriptInterface
        fun saveProject(name: String, sceneJson: String): String = storage.saveProject(name, sceneJson)

        @JavascriptInterface
        fun loadProject(name: String): String = storage.loadProject(name)

        @JavascriptInterface
        fun exportBundle(name: String): String = storage.exportProjectBundle(name)
    }

    override fun onResume() {
        super.onResume()
        glView.onResume()
    }

    override fun onPause() {
        glView.onPause()
        super.onPause()
    }

    override fun onDestroy() {
        glView.queueEvent { NativeEngine.nativeShutdown() }
        super.onDestroy()
    }
}
