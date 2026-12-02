param([string]$Source = "$PSScriptRoot/../android/artwork/launcher-source.jpg")
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$res = [IO.Path]::GetFullPath("$PSScriptRoot/../android/app/src/main/res")
$sourceImage = [Drawing.Image]::FromFile([IO.Path]::GetFullPath($Source))
try {
    $side = [Math]::Min($sourceImage.Width, $sourceImage.Height)
    $crop = [Drawing.RectangleF]::new(($sourceImage.Width-$side)/2, ($sourceImage.Height-$side)/2, $side, $side)
    function Write-Icon([string]$Path, [int]$Size, [int]$Inset) {
        [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($Path)) | Out-Null
        $bitmap = [Drawing.Bitmap]::new($Size, $Size, [Drawing.Imaging.PixelFormat]::Format32bppArgb)
        $graphics = [Drawing.Graphics]::FromImage($bitmap)
        try {
            $graphics.Clear([Drawing.Color]::Transparent)
            $graphics.InterpolationMode = [Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
            $graphics.PixelOffsetMode = [Drawing.Drawing2D.PixelOffsetMode]::HighQuality
            $attributes = [Drawing.Imaging.ImageAttributes]::new()
            try {
                $attributes.SetWrapMode([Drawing.Drawing2D.WrapMode]::TileFlipXY)
                $destination = [Drawing.Rectangle]::new($Inset,$Inset,$Size-2*$Inset,$Size-2*$Inset)
                $graphics.DrawImage($sourceImage,$destination,$crop.X,$crop.Y,$crop.Width,$crop.Height,[Drawing.GraphicsUnit]::Pixel,$attributes)
                $bitmap.Save($Path,[Drawing.Imaging.ImageFormat]::Png)
            } finally { $attributes.Dispose() }
        } finally { $graphics.Dispose(); $bitmap.Dispose() }
    }
    foreach ($entry in @{mdpi=48;hdpi=72;xhdpi=96;xxhdpi=144;xxxhdpi=192}.GetEnumerator()) {
        Write-Icon "$res/mipmap-$($entry.Key)/ic_launcher.png" $entry.Value 0
    }
    # A 72 dp artwork layer inside Android's 108 dp adaptive canvas keeps the
    # supplied composition visible under round and rounded-square masks.
    Write-Icon "$res/drawable-nodpi/ic_launcher_foreground.png" 432 72
} finally { $sourceImage.Dispose() }
