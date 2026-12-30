# Fixtures deliberately leave the trailing fields of document records at their defaults, so
# that one -Wextra warning is switched off again for the test executables.
function(colorizing_qt_v2_enable_test_warnings target)
    colorizing_qt_v2_enable_warnings(${target})
    if(NOT MSVC)
        target_compile_options(${target} PRIVATE -Wno-missing-field-initializers)
    endif()
endfunction()

add_executable(colorizing_qt_v2_tests
    CanvasLayoutTests.cpp
    ColorSetTests.cpp
    CompactStorageTests.cpp
    ComponentIdTests.cpp
    BookmarksTests.cpp
    CromcExportTests.cpp
    SigningTests.cpp
    DrawingToolsTests.cpp
    EditCommandTests.cpp
    FrameDumpImportTests.cpp
    FrameMoveMarksTests.cpp
    LegacyCromFramesTests.cpp
    LegacyCromMetadataTests.cpp
    LegacyCrpOriginalsTests.cpp
    LegacyProjectFileReaderTests.cpp
    LegacyProjectIoTests.cpp
    LegacyProjectSerializerTests.cpp
    LicenseTests.cpp
    ExportVersionTests.cpp
    NativeOriginalProjectTests.cpp
    PackageTests.cpp
    PlaybackIdentificationTests.cpp
    ProjectCheckTests.cpp
    ProjectDocumentTests.cpp
    ProjectFileTests.cpp
    ProjectGeometryTests.cpp
    RuntimePreviewTests.cpp
    SameFramesTests.cpp
    EditBatchTests.cpp
    FrameSettingsCopyTests.cpp
    DofEventTests.cpp
    FrameTriggerTests.cpp
    SceneEditTests.cpp
    SceneTests.cpp
    SectionsTests.cpp
    FrameMoveTests.cpp
    SelectionEditTests.cpp
    SpeakerLightTests.cpp
    SpriteClipboardTests.cpp
    StateCommandsTests.cpp
    StructureCommandTests.cpp
    TeamTests.cpp
    UpscaleTests.cpp
)

# libserum directly too: the cROMc export test loads what it wrote as a machine does.
target_link_libraries(colorizing_qt_v2_tests
    PRIVATE
        colorizing_qt_v2_core
        serum_static
)

colorizing_qt_v2_enable_test_warnings(colorizing_qt_v2_tests)
target_compile_definitions(colorizing_qt_v2_tests PRIVATE
    COLORIZING_LEGACY_FIXTURES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fixtures/legacy")

add_test(NAME colorizing_qt_v2_tests COMMAND colorizing_qt_v2_tests)

# Manual check against real projects: reports where a load + serialize differs from disk.
add_executable(colorizing_qt_v2_roundtrip
    LegacyRoundTripTool.cpp
)

target_link_libraries(colorizing_qt_v2_roundtrip
    PRIVATE
        colorizing_qt_v2_core
)

colorizing_qt_v2_enable_warnings(colorizing_qt_v2_roundtrip)

if(TARGET colorizing_qt_v2_widgets)
    add_executable(colorizing_qt_v2_widget_tests
        AppHelpersWidgetTests.cpp
        AutosaveWidgetTests.cpp
        FramesClipboardWidgetTests.cpp
        GitHubWidgetTests.cpp
        TeamSessionWidgetTests.cpp
        TeamControllerWidgetTests.cpp
        BigOriginalWidgetTests.cpp
        CanvasEditControllerTests.cpp
        DmdOutputWidgetTests.cpp
        EditorPluginsWidgetTests.cpp
        HelperLinesWidgetTests.cpp
        ScenesWidgetTests.cpp
        SpeakerLightWidgetTests.cpp
        PluginStoreWidgetTests.cpp
        PupHostWidgetTests.cpp
        SettingsWidgetTests.cpp
        HandbookWidgetTests.cpp
        ColorWidgetTests.cpp
        DumpImportWidgetTests.cpp
        DynamicZoneWidgetTests.cpp
        QuickActionsWidgetTests.cpp
        FloatingSectionsWidgetTests.cpp
        SectionBoardWidgetTests.cpp
        EditorMatchesRuntimeTests.cpp
        FramePreviewWidgetRenderTests.cpp
        FrameTesterWidgetTests.cpp
        FrameSettingsWidgetTests.cpp
        GifExportWidgetTests.cpp
        GifWriterWidgetTests.cpp
        NativeOriginalWidgetTests.cpp
        PlaneLabelsWidgetTests.cpp
        ProjectCheckWidgetTests.cpp
        ProjectTaskWidgetTests.cpp
        RuntimeViewWidgetTests.cpp
        SelectionWidgetTests.cpp
        ShortcutsWidgetTests.cpp
        ImageImportWidgetTests.cpp
        FramesPngExportWidgetTests.cpp
        SplitSectionsWidgetTests.cpp
        SigningWidgetTests.cpp
    VideoClipWidgetTests.cpp
    )

    # Qt Test, a part of Qt Base, types the keys that shortcuts are tested with.
    find_package(Qt6 REQUIRED COMPONENTS Test)
    target_link_libraries(colorizing_qt_v2_widget_tests
        PRIVATE
            colorizing_qt_v2_widgets
            Qt6::Test
        )

    # A plugin that does nothing, for the store's test to install and load.
    add_library(colorizing_qt_v2_store_test_plugin MODULE StoreTestPlugin.cpp)
    colorizing_qt_v2_enable_test_warnings(colorizing_qt_v2_store_test_plugin)
    add_dependencies(colorizing_qt_v2_widget_tests colorizing_qt_v2_store_test_plugin)

    colorizing_qt_v2_enable_test_warnings(colorizing_qt_v2_widget_tests)
    colorizing_qt_v2_copy_media_runtime(colorizing_qt_v2_widget_tests)
    target_compile_definitions(colorizing_qt_v2_widget_tests PRIVATE
        COLORIZING_STORE_TEST_PLUGIN="$<TARGET_FILE:colorizing_qt_v2_store_test_plugin>"
        COLORIZING_LEGACY_FIXTURES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fixtures/legacy"
        COLORIZING_PUP_FIXTURES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fixtures/pup")

    add_test(NAME colorizing_qt_v2_widget_tests COMMAND colorizing_qt_v2_widget_tests)

    # Manual check against real projects: where the editor's renderer differs from libserum.
    add_executable(colorizing_qt_v2_preview_diff
        PreviewDiffTool.cpp
    )

    target_link_libraries(colorizing_qt_v2_preview_diff
        PRIVATE
            colorizing_qt_v2_widgets
    )

    colorizing_qt_v2_enable_warnings(colorizing_qt_v2_preview_diff)
endif()
