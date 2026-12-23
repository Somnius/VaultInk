package com.lefteros.vaultink

import android.content.Context
import org.json.JSONArray
import org.json.JSONObject
import java.io.File

/**
 * Notes and shared files kept on the phone until the reader can be reached. Each item is a folder
 * in the app's files: `item.json` plus its files (a note's pictures, or the shared book). Items
 * survive the app closing; they're sent oldest first when the reader is found, and each one is
 * deleted only after the reader accepted it.
 */
object Outbox {
    private fun root(context: Context) = File(context.filesDir, "outbox").apply { mkdirs() }

    private fun newItem(context: Context): File {
        val dir = File(root(context), "${System.currentTimeMillis()}-${(1000..9999).random()}")
        dir.mkdirs()
        return dir
    }

    /** Moves `file` into `dir`; false when it's gone (the system cleared the cache). */
    private fun moveInto(dir: File, file: File): Boolean {
        val dest = File(dir, file.name)
        if (file.renameTo(dest)) return true
        return try {
            file.copyTo(dest, overwrite = true)
            true
        } catch (e: NoSuchFileException) {
            false
        }
    }

    /** A note for `/Vaults/<vault>/<folder>`, with its pictures (moved into the outbox). */
    fun addNote(context: Context, vault: String, folder: String, title: String, text: String, pictures: List<File>) {
        val dir = newItem(context)
        val names = JSONArray()
        for (p in pictures) if (moveInto(dir, p)) names.put(p.name)
        val json = JSONObject().put("type", "note").put("vault", vault).put("folder", folder)
            .put("title", title).put("text", text).put("pictures", names)
        File(dir, "item.json").writeText(json.toString())
    }

    /** A shared book or comic for `folder` on the card (`/Books`, `/Comics`); false when the file is gone. */
    fun addFile(context: Context, folder: String, file: File): Boolean {
        val dir = newItem(context)
        if (!moveInto(dir, file)) {
            dir.deleteRecursively()
            return false
        }
        File(dir, "item.json").writeText(JSONObject().put("type", "file").put("folder", folder).put("name", file.name).toString())
        return true
    }

    /** A finished Markdown file (an imported note) for `/Vaults/<vault>/<folder>/<name>`. */
    fun addMarkdown(context: Context, vault: String, folder: String, name: String, markdown: String) {
        val dir = newItem(context)
        File(dir, "note.md").writeText(markdown)
        File(dir, "item.json").writeText(
            JSONObject().put("type", "markdown").put("vault", vault).put("folder", folder).put("name", name).toString())
    }

    /**
     * A small file for an exact `path` on the card (text for the reader's "From phone" button); it
     * replaces whatever is there. A newer item for the same path drops the older one, so only the
     * last text typed reaches the reader.
     */
    fun addPath(context: Context, path: String, bytes: ByteArray) {
        for (dir in items(context)) {
            val json = runCatching { JSONObject(File(dir, "item.json").readText()) }.getOrNull() ?: continue
            if (json.optString("type") == "path" && json.optString("path") == path) dir.deleteRecursively()
        }
        val dir = newItem(context)
        File(dir, "data").writeBytes(bytes)
        File(dir, "item.json").writeText(JSONObject().put("type", "path").put("path", path).toString())
    }

    private fun items(context: Context): List<File> =
        root(context).listFiles()?.filter { File(it, "item.json").isFile }?.sortedBy { it.name }.orEmpty()

    fun count(context: Context): Int = items(context).size

    /**
     * Sends what's waiting; stops when the reader went away, and leaves an item the reader refuses for
     * the next time. One send at a time, so nothing goes out twice. Returns how many were sent.
     */
    @Synchronized
    fun send(context: Context, client: DeviceClient): Int {
        var sent = 0
        for (dir in items(context)) {
            try {
                val json = JSONObject(File(dir, "item.json").readText())
                when (json.optString("type")) {
                    "note" -> sendNote(client, dir, json)
                    "markdown" -> {
                        val folder = "/Vaults/" + json.getString("vault") + "/" + ReaderApi.noteFolder(json.getString("folder"))
                        val file = File(dir, "note.md")
                        if (!file.isFile) throw org.json.JSONException("file missing")
                        client.ensureFolder(folder)
                        client.upload(folder, DeviceClient.safeFileName(json.getString("name")), file, "text/markdown")
                    }
                    "path" -> {
                        val file = File(dir, "data")
                        if (!file.isFile) throw org.json.JSONException("file missing")
                        client.putFile(json.getString("path"), file.readBytes(), "application/octet-stream")
                    }
                    "file" -> {
                        val folder = json.getString("folder")
                        val file = File(dir, json.getString("name"))
                        if (!file.isFile) throw org.json.JSONException("file missing")  // nothing left to send
                        client.ensureFolder(folder)
                        client.upload(folder, DeviceClient.safeFileName(file.name), file.length(), { file.inputStream() }) { _, _ -> }
                    }
                }
            } catch (e: org.json.JSONException) {
                // A broken item would block the queue for ever: drop it.
            } catch (e: DeviceClient.Refused) {
                continue
            } catch (e: Exception) {
                // The reader went away (IOException) or something unexpected: keep it for next time.
                return sent
            }
            dir.deleteRecursively()
            sent++
        }
        return sent
    }

    private fun sendNote(client: DeviceClient, dir: File, json: JSONObject) {
        val vaultPath = "/Vaults/" + json.getString("vault")
        val notePath = "$vaultPath/" + ReaderApi.noteFolder(json.getString("folder"))
        val title = DeviceClient.safeName(json.getString("title")).ifEmpty { "Note" }
        client.ensureFolder(notePath)
        val links = StringBuilder()
        val pictures = json.optJSONArray("pictures") ?: JSONArray()
        if (pictures.length() > 0) client.ensureFolder("$vaultPath/attachments")
        for (i in 0 until pictures.length()) {
            val p = File(dir, pictures.getString(i))
            if (!p.isFile) continue
            val saved = client.upload("$vaultPath/attachments", DeviceClient.safeFileName(p.name), p, "application/octet-stream")
            links.append("\n![[").append(saved).append("]]")
        }
        val body = noteBody(title, json.getString("text"), links.toString())
        client.upload(notePath, "$title.md", body.toByteArray(), "text/markdown")
    }

    fun noteBody(title: String, text: String, links: String): String =
        "# $title\n\n${text.trimEnd()}\n" + (if (links.isEmpty()) "" else "$links\n")
}
