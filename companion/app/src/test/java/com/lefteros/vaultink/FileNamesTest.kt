package com.lefteros.vaultink

import org.junit.Assert.assertEquals
import org.junit.Rule
import org.junit.Test
import org.junit.rules.TemporaryFolder
import java.io.File

/** Names for the card (DeviceClient) and the draft kept while Android has the app closed. */
class FileNamesTest {
    @get:Rule
    val folder = TemporaryFolder()

    @Test
    fun aLongFileNameKeepsItsExtension() {
        val name = DeviceClient.safeFileName("J. R. R. " + "x".repeat(120) + ".epub")
        assertEquals(100, name.length)
        assertEquals("epub", File(name).extension)
        assertEquals("/Books", shareFolderFor(name))
    }

    @Test
    fun shortFileNamesStay() {
        assertEquals("a b.epub", DeviceClient.safeFileName("a:b.epub"))
        assertEquals("book", DeviceClient.safeFileName("book"))
        assertEquals("hidden", DeviceClient.safeFileName(".hidden"))
        assertEquals("", DeviceClient.safeFileName(".."))
        assertEquals("Vol. 1 of the story", DeviceClient.safeFileName("Vol. 1 of the story"))
    }

    @Test
    fun aNameIsNotCutInsideAnEmoji() {
        assertEquals("a".repeat(99), DeviceClient.safeName("a".repeat(99) + "\uD83D\uDE00"))
        assertEquals("a".repeat(94) + ".epub", DeviceClient.safeFileName("a".repeat(94) + "\uD83D\uDE00.epub"))
    }

    @Test
    fun aTakenNameGetsANumber() {
        assertEquals("image.jpg", DeviceClient.freeFile(folder.root, "image.jpg").name)
        folder.newFile("image.jpg")
        assertEquals("image-2.jpg", DeviceClient.freeFile(folder.root, "image.jpg").name)
        folder.newFile("image-2.jpg")
        assertEquals("image-3.jpg", DeviceClient.freeFile(folder.root, "image.jpg").name)
    }

    @Test
    fun aDraftComesBackWithoutTheFilesThatAreGone() {
        val picture = folder.newFile("p.jpg")
        val draft = Draft("Title", "Line 1\nΓραμμή 2", listOf(picture, File(folder.root, "gone.jpg")),
            refused = listOf("a.pdf"), shareId = 7)
        assertEquals(draft.copy(pictures = listOf(picture)), Draft.fromJson(draft.toJson()))
        assertEquals(Draft(), Draft.fromJson(Draft().toJson()))
    }
}
