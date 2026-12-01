set_project("StarfieldSymbolProbe")
set_version("0.1.1")
set_languages("cxx23")

set_defaultmode("releasedbg")
add_rules("mode.debug", "mode.releasedbg", "mode.release")
includes("../commonlibsf")

local plugin_name = "StarfieldSymbolProbe"

target(plugin_name)
    add_deps("commonlibsf")
    add_rules("commonlibsf.plugin", {
        name = plugin_name,
        author = "drvictorvs",
        description = "Runtime evidence collector for Starfield symbol recovery"
    })
    add_files("src/**.cpp")
    add_headerfiles("include/**.h")
    add_includedirs("include")
    add_defines("NOMINMAX", "WIN32_LEAN_AND_MEAN")
    set_pcxxheader("include/PCH.h")
    set_policy("build.warning", true)
    -- Record only the PDB's file name in the DLL, not the build machine's path.
    add_ldflags("/PDBALTPATH:%_PDB%", { force = true })

    after_build(function (target)
    local out = path.join(
        os.projectdir(),
        "dist",
        "Data",
        "SFSE",
        "Plugins"
    )

    os.mkdir(out)
    os.cp(target:targetfile(), out)

    if is_mode("releasedbg") then
        local pdb = target:symbolfile()

        assert(
            pdb and os.isfile(pdb),
            "releasedbg build did not generate a PDB: " ..
            tostring(pdb)
        )

        os.cp(pdb, out)

        cprint(
            "${green}PDB copied: ${clear}" ..
            pdb
        )
    end
end)
