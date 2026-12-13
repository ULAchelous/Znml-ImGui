package io.ula.znml.view

import android.content.Context
import android.content.pm.ApplicationInfo
import android.graphics.Bitmap
import android.graphics.Canvas
import android.graphics.Paint
import android.graphics.PixelFormat
import android.graphics.PorterDuff
import android.graphics.PorterDuffXfermode
import android.health.connect.datatypes.AppInfo
import android.provider.ContactsContract
import android.util.AttributeSet
import android.util.Log
import android.view.MotionEvent
import android.view.SurfaceHolder
import android.view.SurfaceView
import io.ula.znml.bridge.ImGuiNative
import androidx.core.graphics.createBitmap
import androidx.core.graphics.get
import io.ula.znml.getModuleLibraryPath
import kotlin.concurrent.withLock
import java.lang.Thread.sleep
import java.util.concurrent.locks.ReentrantLock

class OverlayView : SurfaceView , SurfaceHolder.Callback{
    constructor(ctx : Context,info: ApplicationInfo) : super(ctx){
        moduleAppInfo = info
    }
    @Volatile private var ImGui: ImGuiNative = ImGuiNative()
    @Volatile private var renderThread: Thread? = null
    @Volatile private var running = false;
    @Volatile var bitmap: Bitmap? = null
    var lastWidth: Int = -1
    var lastHeight: Int = -1
    var lastFormat: Int = -1

    val moduleAppInfo : ApplicationInfo

    @Volatile private var mouseX = 0f
    @Volatile private var mouseY = 0f
    @Volatile private var mouseDown = false
    @Volatile private var pendingWheel = 0f

    private val mutex = ReentrantLock()
    private var gestureOwned = false

    init{
        holder.addCallback(this)
        holder.setFormat(PixelFormat.RGBA_8888)
        Log.i("Znml/Overlay", "OverlayView constructed")
    }

    override fun onTouchEvent(e: MotionEvent): Boolean {
        val x = e.getX(0)
        val y = e.getY(0)

        if(bitmap != null && bitmap!!.get(x.toInt(),y.toInt()) == 0x00000000)
            return false;
        gestureOwned = ImGui.getDisplay()
        when (e.actionMasked) {
            MotionEvent.ACTION_DOWN -> {

                if(!gestureOwned) return false
                mouseX = x; mouseY = y
                parent?.requestDisallowInterceptTouchEvent(true)
                mouseDown = true
                return true
            }
            MotionEvent.ACTION_MOVE -> {
                mouseX = x; mouseY = y
                return true
            }
            MotionEvent.ACTION_UP -> {
                mouseX = x; mouseY = y
                mouseDown = false
                gestureOwned = false
                parent?.requestDisallowInterceptTouchEvent(false)
                return true
            }
            MotionEvent.ACTION_CANCEL -> {
                if (!gestureOwned) return false
                mouseDown = false
                gestureOwned = false
                parent?.requestDisallowInterceptTouchEvent(false)
                return true
            }
            MotionEvent.ACTION_SCROLL -> {
                val dy = e.getAxisValue(MotionEvent.AXIS_VSCROLL)
                if (gestureOwned) { pendingWheel += dy; return true }
                return false
            }
            else -> return gestureOwned
        }
    }

    override fun surfaceChanged(var1: SurfaceHolder, format: Int, width: Int, height: Int){
        if(width <= 0 || height <= 0)
            return;
        if(width == lastWidth && height == lastHeight && lastFormat == format)
            return;
        if(lastWidth == -1 && lastHeight == -1 && lastFormat == -1) {
            ImGui = ImGuiNative(width, height, this.context)
            ImGui.setUIScale(4.0f)
            ImGui.setFontScale(4.0f)
            ImGui.init(ImGui.byteBuffer,width,height)
        }

        mutex.withLock {
            bitmap?.recycle()
            bitmap = createBitmap(width, height)

            lastWidth = width
            lastHeight = height
            lastFormat = format
            ImGui.onChanged(format,width,height)
            startRenderThread()
        }
        Log.i("Znml/Overlay", "surfaceChanged " + width + "x" + height)
    }

    override fun surfaceCreated(var1: SurfaceHolder){
    }

    override fun surfaceDestroyed(var1: SurfaceHolder){
        stopRenderThread()
        ImGui.destroy()
    }

    private fun startRenderThread(){
        if(running)
            return;
        renderThread = Thread({
            while(running){
                mutex.withLock {
                    val bmp = bitmap
                    if (bmp == null) { sleep(8); return@withLock }
                    val nb = ImGui

                    nb.setMouseState(mouseX,mouseY,mouseDown,pendingWheel)
                    nb.render()
                    nb.byteBuffer.rewind()
                    bmp.copyPixelsFromBuffer(nb.byteBuffer)
                    var canvas: Canvas? = null;
                    try{
                        canvas = holder.lockCanvas()
                        if(canvas != null) {
                            val paint = Paint().apply { xfermode =
                                PorterDuffXfermode(PorterDuff.Mode.SRC)
                            }
                            canvas.drawBitmap(bmp, 0f, 0f, paint)
                        }
                    }catch (t: Throwable){
                        Log.e("Znml/Overlay","Failed to draw Canvas: " + t.message!!)
                        sleep(1000/60)
                    }
                    if(canvas != null){
                        try {
                            holder.unlockCanvasAndPost(canvas)
                        }catch (t: Throwable){
                            Log.e("Znml/Overlay","Failed to unlock Canvas: " + t.message!!)
                            sleep(1000/60)
                        }
                    }
                }
                sleep(1000/60)
            }
        },"OverlayRender")
        running = true
        renderThread!!.start()
    }
    private fun stopRenderThread(){
        running = false;
        if(renderThread != null && renderThread!!.isAlive)
            renderThread!!.join()
    }
}