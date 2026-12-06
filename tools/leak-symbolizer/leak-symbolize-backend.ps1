# ++C Runtime Library
# Licensed under the MIT License

$ErrorActionPreference = 'Stop'

function Get-PeImageBase {
    param(
        [Parameter(Mandatory)]
        [string]$Path
    )

    $stream = [IO.File]::OpenRead($Path)

    try {
        $reader = [IO.BinaryReader]::new($stream)

        try {
            $stream.Position = 0x3C
            $peOffset = $reader.ReadInt32()

            if ($peOffset -lt 0 -or $peOffset -gt ($stream.Length - 64)) {
                throw 'Invalid PE header offset'
            }

            $stream.Position = $peOffset

            if ($reader.ReadUInt32() -ne 0x00004550) {
                throw 'Invalid PE signature'
            }

            $stream.Position = $peOffset + 24
            $magic = $reader.ReadUInt16()

            switch ($magic) {
                0x10B {
                    $stream.Position = $peOffset + 52
                    return [uint64]$reader.ReadUInt32()
                }

                0x20B {
                    $stream.Position = $peOffset + 48
                    return $reader.ReadUInt64()
                }

                default {
                    throw 'Unsupported PE format'
                }
            }
        }
        finally {
            $reader.Dispose()
        }
    }
    finally {
        $stream.Dispose()
    }
}

function Get-SymbolizerArguments {
    param(
        [string]$Executable,
        [string]$Pdb
    )

    $arguments = @(
        '--obj', $Executable
        '--functions=linkage'
        '--no-inlines'
        '--demangle'
    )

    if ($Pdb) {
        $arguments += @('--pdb', $Pdb)
    }

    return $arguments
}

function Resolve-LeakAddress {
    param(
        [uint64]$Address,
        [string[]]$SymbolizerArguments
    )

    $formattedAddress = '0x{0:x}' -f $Address

    $result = @(
        & llvm-symbolizer @SymbolizerArguments $formattedAddress
    )

    if ($LASTEXITCODE -ne 0) {
        [Console]::Error.WriteLine(
            "llvm-symbolizer failed for $formattedAddress"
        )
        return
    }

    $result = @(
        $result | Where-Object {
            -not [string]::IsNullOrWhiteSpace([string]$_)
        }
    )

    if ($result.Count -eq 0 -or $result[0] -eq '??') {
        return
    }

    $location = ($result | Select-Object -First 2) -join ' '

    [Console]::Out.WriteLine("xxc-leak:       at $location")
}


function Invoke-LeakSymbolization {
    $executable = $env:SYMS_EXE
    $pdb = $env:SYMS_PDB

    try {
        $imageBase = Get-PeImageBase -Path $executable
    }
    catch {
        [Console]::Error.WriteLine($_.Exception.Message)
        exit 2
    }

    $symbolizerArguments = Get-SymbolizerArguments `
        -Executable $executable `
        -Pdb $pdb

    while ($null -ne ($line = [Console]::In.ReadLine())) {
        [Console]::Out.WriteLine($line)

        if ($line -notmatch '\([^()]*\+0x([0-9a-fA-F]+)\)') {
            continue
        }

        try {
            $offset = [Convert]::ToUInt64($Matches[1], 16)
        }
        catch {
            continue
        }

        if ($offset -eq 0) {
            continue
        }

        $address = [uint64]($imageBase + $offset - 1)

        Resolve-LeakAddress `
            -Address $address `
            -SymbolizerArguments $symbolizerArguments
    }
}


Invoke-LeakSymbolization
