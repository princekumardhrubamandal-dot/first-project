package com.zeronex.engine

object NativeEngine {
    init {
        System.loadLibrary("zeronex_android")
    }

    external fun nativeInit(isLowRamDevice: Boolean): Boolean
    external fun nativeResize(width: Int, height: Int)
    external fun nativeStep(deltaSec: Float): String
    external fun nativeDispatchJson(jsonCommand: String): String
    external fun nativeTouch(action: Int, x: Float, y: Float)
    external fun nativeShutdown()
}
