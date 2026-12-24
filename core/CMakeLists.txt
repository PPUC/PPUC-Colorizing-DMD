add_library(colorizing_qt_v2_core STATIC
    document/ComponentId.cpp
    document/CompactArray.cpp
    document/EditorMetadata.cpp
    document/ProjectTime.cpp
    document/ProjectTime.h
    document/ProjectCheck.cpp
    document/ProjectLicense.cpp
    document/DofEvents.cpp
    document/Triggers.cpp
    document/ProjectSnapshot.cpp
    document/Upscale.cpp
    document/ProjectDocument.cpp
    edit/AutoCopy.cpp
    edit/Bookmarks.cpp
    edit/ColorModel.cpp
    edit/ColorSetEdits.cpp
    edit/CopyPaste.cpp
    edit/DrawingGeometry.cpp
    edit/DrawingTools.cpp
    edit/EditBatch.cpp
    edit/EditCommand.cpp
    edit/FrameContentCommand.cpp
    edit/FrameMove.cpp
    edit/FrameMoveMarks.cpp
    edit/FrameSettingsCopy.cpp
    edit/FrameTags.cpp
    edit/FramePixelSelection.cpp
    edit/HelperLines.cpp
    edit/PlaneSelection.cpp
    edit/RecolorHelpers.cpp
    edit/AssetUse.cpp
    edit/ProjectRepair.cpp
    edit/SameFrames.cpp
    edit/SceneEdits.cpp
    edit/DocumentStateCommand.cpp
    edit/LicenseEdits.cpp
    edit/PackageImport.cpp
    edit/SpeakerLightEdits.cpp
    edit/SpriteClipboard.cpp
    edit/ScrollFill.cpp
    edit/SourceFrame.cpp
    edit/Sections.cpp
    edit/SpriteAssignment.cpp
    edit/SpriteAssignment.h
    edit/StateCommands.cpp
    edit/StructureCommand.cpp
    edit/SigningNotice.cpp
    edit/UndoHistories.cpp
    export/GifWriter.cpp
    import/DumpFile.cpp
    import/FrameDumpImport.cpp
    import/FrameDumpReader.cpp
    legacy/CrpxFile.cpp
    legacy/LegacyByteSource.cpp
    legacy/LegacyCromFrames.cpp
    legacy/LegacyCromMetadata.cpp
    legacy/LegacyCrpOriginals.cpp
    legacy/LegacyCrzArchive.cpp
    legacy/LegacyProjectFileReader.cpp
    legacy/LegacyProjectIo.cpp
    legacy/LegacyProjectSerializer.cpp
    legacy/LegacySnapshotBuilder.cpp
    project/Json.cpp
    project/ProjectFile.cpp
    project/ProjectFolder.cpp
    project/ZipArchive.cpp
    render/CanvasLayout.cpp
    render/ProjectGeometry.cpp
    runtime/FrameIdentification.cpp
    runtime/CromcExport.cpp
    runtime/FrameTester.cpp
    runtime/RuntimePreview.cpp
    runtime/Scenes.cpp
    runtime/SpeakerLightPlayer.cpp
    team/Claims.cpp
    team/TeamChanges.cpp
    team/TeamHistory.cpp
    team/TeamMerge.cpp
)

target_include_directories(colorizing_qt_v2_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

# PRIVATE: only document/CompactArray.cpp (lz4), legacy/LegacyCrzArchive.cpp,
# runtime/CromcExport.cpp, runtime/RuntimePreview.cpp, runtime/Scenes.cpp and
# runtime/SnapshotSource.h (included by the two runtime files before it) include libserum
# headers, and import/DumpFile.cpp and project/ZipArchive.cpp its miniz, and they must not reach
# the targets that link the core.
target_link_libraries(colorizing_qt_v2_core
    PRIVATE
        serum_static
        ws2812fx_desktop
)

colorizing_qt_v2_enable_warnings(colorizing_qt_v2_core)
