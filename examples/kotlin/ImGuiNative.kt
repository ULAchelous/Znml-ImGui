package io.ula.znml.bridge

import android.content.Context
import io.ula.znml.utils.SystemKeyboardUtil
import java.nio.ByteBuffer
import java.nio.ByteOrder

class ImGuiNative(
    var width: Int = 1,
    var height: Int = 1,
    val context: Context? = null
){
    var byteBuffer: ByteBuffer
    var keyboardUtil: SystemKeyboardUtil? = context?.let { SystemKeyboardUtil(it) }
    init {
        require(width > 0 && height > 0) { "invalid size: ${width}x${height}" }
        val size = width.toLong() * height * 4
        require(size <= Int.MAX_VALUE) { "buffer too large: $size" }

        byteBuffer = ByteBuffer
            .allocateDirect(size.toInt())
            .order(ByteOrder.nativeOrder())
    }

    fun onChanged(format : Int,width : Int,height: Int){
        if(width != this.width || height != this.height) {
            byteBuffer = ByteBuffer
                .allocateDirect((width.toLong() * height * 4).toInt())
                .order(ByteOrder.nativeOrder())
        }
        this.width = width
        this.height = height
        changed(byteBuffer,format,width,height)
    }

    private fun nativeKeyboardCallback(){
        keyboardUtil?.let {
            it.onTextChanged = { text -> pushStringInput(text) }
            it.show { str -> pushStringInput(str) }
        }
    }

    external fun setDisplay(show: Boolean)
    external fun getDisplay() : Boolean

    external fun setMouseState(x: Float,y: Float,down: Boolean,wheel: Float)

    external fun pushStringInput(input: String)

    external fun setUIScale(scale: Float)
    external fun setFontScale(scale: Float)
    external fun render()
    external fun init(buffer: ByteBuffer, width: Int, height: Int)
    external fun destroy()
    private external fun changed(buffer: ByteBuffer,format : Int,width : Int,height: Int)
}