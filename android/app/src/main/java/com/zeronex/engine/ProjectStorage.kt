package com.zeronex.engine

import android.content.Context
import org.json.JSONArray
import org.json.JSONObject
import java.io.File
import java.util.zip.ZipEntry
import java.util.zip.ZipOutputStream

class ProjectStorage(private val context: Context) {
    private val projectsDir = File(context.filesDir, "ZeroNexProjects").apply { mkdirs() }

    private fun sanitize(name: String): String =
        name.replace(Regex("[^A-Za-z0-9_\\-]"), "_").ifBlank { "UntitledProject" }

    fun listProjects(): String {
        val arr = JSONArray()
        projectsDir.listFiles { f -> f.isDirectory }?.sortedBy { it.name }?.forEach { dir ->
            val manifest = File(dir, "project.znx.json")
            val obj = JSONObject()
            obj.put("name", dir.name)
            obj.put("hasScene", File(dir, "main_scene.json").exists())
            obj.put("updatedAt", manifest.lastModified())
            arr.put(obj)
        }
        return arr.toString()
    }

    fun saveProject(projectName: String, sceneJson: String): String {
        val safe = sanitize(projectName)
        val dir = File(projectsDir, safe).apply { mkdirs() }
        val sceneFile = File(dir, "main_scene.json")
        if (sceneFile.exists()) {
            sceneFile.copyTo(File(dir, "main_scene.json.bak"), overwrite = true)
        }
        sceneFile.writeText(sceneJson)

        val meta = JSONObject().apply {
            put("engine", "ZeroNex")
            put("version", "1.0.0")
            put("name", safe)
            put("entryScene", "main_scene.json")
        }
        File(dir, "project.znx.json").writeText(meta.toString(2))
        return JSONObject().put("ok", true).put("path", dir.absolutePath).toString()
    }

    fun loadProject(projectName: String): String {
        val safe = sanitize(projectName)
        val sceneFile = File(File(projectsDir, safe), "main_scene.json")
        return if (sceneFile.exists()) {
            JSONObject().put("ok", true).put("scene", JSONObject(sceneFile.readText())).toString()
        } else {
            JSONObject().put("ok", false).put("error", "Project not found").toString()
        }
    }

    fun exportProjectBundle(projectName: String): String {
        val safe = sanitize(projectName)
        val dir = File(projectsDir, safe)
        if (!dir.exists()) {
            return JSONObject().put("ok", false).put("error", "Save project before exporting.").toString()
        }
        val exportDir = File(context.getExternalFilesDir(null) ?: context.filesDir, "ZeroNexExports").apply { mkdirs() }
        val zipFile = File(exportDir, "$safe.znxbundle")
        ZipOutputStream(zipFile.outputStream()).use { zos ->
            dir.listFiles()?.forEach { file ->
                if (file.isFile && !file.name.endsWith(".bak")) {
                    zos.putNextEntry(ZipEntry(file.name))
                    file.inputStream().use { it.copyTo(zos) }
                    zos.closeEntry()
                }
            }
        }
        return JSONObject().put("ok", true).put("bundlePath", zipFile.absolutePath).toString()
    }
}
