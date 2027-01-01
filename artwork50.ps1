param([string]$Output=(Join-Path $PWD 'Versus50'),[string]$Roster=(Join-Path $PWD 'roster50.json'))
Add-Type -AssemblyName System.Drawing
$ErrorActionPreference='Stop'
$mods=@(Get-Content -LiteralPath $Roster -Raw -Encoding utf8|ConvertFrom-Json)
function Brush50($hex){[Drawing.SolidBrush]::new([Drawing.ColorTranslator]::FromHtml("#$hex"))}
$panel=Brush50 '242A4B';$txt=Brush50 'F2F5FF';$menta=Brush50 '69EFE0';$oro=Brush50 '63FFF1';$muted=Brush50 '515879'
$ft=[Drawing.Font]::new('Arial Black',10,[Drawing.FontStyle]::Regular,[Drawing.GraphicsUnit]::Pixel)
$small=[Drawing.Font]::new('Arial Black',9,[Drawing.FontStyle]::Regular,[Drawing.GraphicsUnit]::Pixel)
$fmt=[Drawing.StringFormat]::new()
$fmt.Alignment='Center';$fmt.LineAlignment='Center';$fmt.FormatFlags='NoWrap';$fmt.Trimming='EllipsisCharacter'
$pages=[int][math]::Ceiling($mods.Count/50)
$icons=[IO.MemoryStream]::new()
$refs=[Drawing.Bitmap]::new(102,(72*$mods.Count),[Drawing.Imaging.PixelFormat]::Format32bppArgb)
$rg=[Drawing.Graphics]::FromImage($refs)
$rg.InterpolationMode='NearestNeighbor';$rg.PixelOffsetMode='Half'


$ink=Brush50 '090B20'
$twilight=Brush50 '151937'
$shine=Brush50 'FFFFFF'
$colors=@('ab5821','ab212f','2166ab','217fab','ab215a','21ab66','2194ab','5a21ab','2154ab','ab8621','ab7621','ab215a','ab4621','3aab21','ab2158','21ab89','a021ab','3121ab','ab2f21','2143ab')
$dark=@('9a4f1d','9a1d2a','1d5c9a','1d739a','9a1d51','1d9a5c','1d859a','511d9a','1d4b9a','9a791d','9a6a1d','9a1d51','9a3f1d','349a1d','9a1d4f','1d9a7b','901d9a','2c1d9a','9a2a1d','1d3d9a')
function Point50($x,$y){[Drawing.Point]::new([int]$x,[int]$y)}
$dot=Brush50 '0C0922'; $dots=[Drawing.SolidBrush]::new([Drawing.Color]::FromArgb(85,$dot.Color))
$rays=[Drawing.SolidBrush]::new([Drawing.Color]::FromArgb(37,234,255,255))
$shine=[Drawing.SolidBrush]::new([Drawing.Color]::FromArgb(101,166,245,255))
$gem=[Drawing.SolidBrush]::new([Drawing.Color]::FromArgb(133,187,254,255))
$black=[Drawing.Pen]::new([Drawing.ColorTranslator]::FromHtml('#647DCC'),1.45)
function facet50($r,$c){
 $x=10+94*$c+$(if($r%2){5}else{-5});$y=1+37*$r
 [Drawing.Point[]]@((Point50 ($x+10) $y),(Point50 ($x+84) $y),(Point50 ($x+94) ($y+18)),(Point50 ($x+84) ($y+36)),(Point50 ($x+10) ($y+36)),(Point50 $x ($y+18)))
}
for($pg=0;$pg -lt $pages;$pg++){
 $bmp=[Drawing.Bitmap]::new(1920,396,[Drawing.Imaging.PixelFormat]::Format24bppRgb)
 $g=[Drawing.Graphics]::FromImage($bmp)
 $g.Clear($ink.Color)
 $focus=[Drawing.Bitmap]::new(1880,140,[Drawing.Imaging.PixelFormat]::Format24bppRgb)
 $fg=[Drawing.Graphics]::FromImage($focus);$fg.Clear($oro.Color)
 $fg.SmoothingMode=[Drawing.Drawing2D.SmoothingMode]::AntiAlias
 $duel=[Drawing.Bitmap]::new(2000,3500,[Drawing.Imaging.PixelFormat]::Format24bppRgb)
 $dg=[Drawing.Graphics]::FromImage($duel)
 $dg.InterpolationMode='NearestNeighbor';$dg.PixelOffsetMode='Half'
 $atlas=[Drawing.Bitmap]::new(2200,2120,[Drawing.Imaging.PixelFormat]::Format24bppRgb)
 $ag=[Drawing.Graphics]::FromImage($atlas);$ag.Clear($twilight.Color)
 $g.ScaleTransform(2,2);$fg.ScaleTransform(2,2);$ag.ScaleTransform(2,2)
 $ag.InterpolationMode=[Drawing.Drawing2D.InterpolationMode]::NearestNeighbor
 $ag.PixelOffsetMode=[Drawing.Drawing2D.PixelOffsetMode]::Half
 $ag.TextRenderingHint=[Drawing.Text.TextRenderingHint]::AntiAliasGridFit
 $g.InterpolationMode=[Drawing.Drawing2D.InterpolationMode]::NearestNeighbor
 $g.PixelOffsetMode=[Drawing.Drawing2D.PixelOffsetMode]::Half
 $g.TextRenderingHint=[Drawing.Text.TextRenderingHint]::AntiAliasGridFit
 for($n=0;$n -lt 50;$n++){
  $i=$pg*50+$n;$r=[int][math]::Floor($n/10);$c=$n%10;$x=10+94*$c+$(if($r%2){5}else{-5});$y=1+37*$r
  $shape=[Drawing.Point[]](facet50 $r $c)
  $poly=[Drawing.Drawing2D.GraphicsPath]::new()
  $poly.AddPolygon($shape);$g.SetClip($poly)
  $g.FillPolygon($twilight,$shape)
  if($i -lt $mods.Count){
   $m=$mods[$i];$im=[Drawing.Bitmap]::new($m.file)
   $tone=Brush50 (@('4055B2','703FC7','2666A4','4B3A9C','305CB6','52319C')[$i%6])
   $fill=[Drawing.Drawing2D.LinearGradientBrush]::new((Point50 ($x+27) $y),(Point50 ($x+44) ($y+37)),$tone.Color,$ink.Color)
   $g.FillRectangle($fill,$x,$y,95,37)
   foreach($u in 14,75){
    $v=($i*13+$u)%17+4
    $g.FillRectangle($gem,($x+$u),($y+$v),1,1)
    $g.FillRectangle($shine,($x+$u+4),($y+24-$v),1,1)
   }
   $g.DrawLine($black,($x+18),$y,($x+76),$y)
   $tone.Dispose()
   $g.DrawImage($im,[Drawing.Rectangle]::new(($x+28),$y,38,26))
   $g.FillRectangle($ink,($x-8),($y+25),110,13)
   $d=if($r%2){-1}else{1}
   $ax=220*($n%5);$ay=106*[int][math]::Floor($n/5)
   $ag.SetClip([Drawing.Rectangle]::new($ax,$ay,220,106))
   $ag.DrawImage($im,[Drawing.Rectangle]::new(($ax+106),$ay,102,72))
   $ag.FillRectangle($dots,$ax,$ay,105,106)
   $rg.DrawImage($im,[Drawing.Rectangle]::new(0,($i*72),102,72))
   $ux=400*($n%5);$uy=350*[int][Math]::Floor($n/5)
   $dg.SetClip([Drawing.Rectangle]::new($ux,$uy,400,350))
   $dg.FillRectangle($ink,$ux,$uy,400,350)
   $pose=$im
   if($m.victory -and $m.victory -ne $m.file){
    try{$pose=[Drawing.Bitmap]::new($m.victory)}catch{$pose=$im}
   }
   try{
    $scale=[Math]::Min(1.0,[Math]::Min(400/$pose.Width,350/$pose.Height))
    $w0=[int]($pose.Width*$scale);$h0=[int]($pose.Height*$scale)
    $dg.DrawImage($pose,[Drawing.Rectangle]::new(($ux+200-$w0/2),($uy+350-$h0),$w0,$h0))
   }finally{if($pose -ne $im){$pose.Dispose()}}
   $im.Dispose();$fill.Dispose()
   $label=$m.name
   if(@($mods|Where-Object name -eq $label).Count -gt 1){$label+=' #'+$m.id.Substring($m.id.Length-4)}
   if($label -eq 'THE ROARING KNIGHT'){$label='Roaring Knight'}
   $font=if($label.Length -gt 14){$small}else{$ft}
   $path=[Drawing.Drawing2D.GraphicsPath]::new()
   $path.AddString($label,$ft.FontFamily,[int]$ft.Style,11,[Drawing.PointF]::new(0,0),[Drawing.StringFormat]::GenericTypographic)
   $bounds=$path.GetBounds()
   $sx=[math]::Min(1.0,72/[math]::Max(1,$bounds.Width))
   $sy=[math]::Min(1.0,8.5/[math]::Max(1,$bounds.Height))
   $mat=[Drawing.Drawing2D.Matrix]::new([single]$sx,0,0,[single]$sy,[single](47-($bounds.Left+$bounds.Width/2)*$sx),[single](7-($bounds.Top+$bounds.Height/2)*$sy))
   $path.Transform($mat);$mat.Dispose()
   $fg.TranslateTransform(($c*94),($r*14));$fg.FillPath($ink,$path);$fg.ResetTransform();$fg.ScaleTransform(2,2)
   $g.SmoothingMode=[Drawing.Drawing2D.SmoothingMode]::None
   $g.TranslateTransform(($x),($y+24));$g.FillPath($txt,$path);$g.ResetTransform();$g.ScaleTransform(2,2)
   $g.SmoothingMode=[Drawing.Drawing2D.SmoothingMode]::None
   $ag.SmoothingMode=[Drawing.Drawing2D.SmoothingMode]::AntiAlias
   $ag.TranslateTransform(($ax+13),($ay+44));$ag.FillPath($txt,$path);$ag.ResetTransform();$ag.ScaleTransform(2,2)
   $ag.SmoothingMode=[Drawing.Drawing2D.SmoothingMode]::None
   $path.Dispose()
   $ag.ResetClip()
  }
  $g.ResetClip();$poly.Dispose()
  $g.DrawPolygon($black,$shape)
  $g.FillRectangle($shine,($x+14),($y+1),25,1)
  $g.FillRectangle($gem,($x+13),($y+1),4,2)
  $g.FillRectangle($dot,($x+16),($y+35),61,1)
  if($i -ge $mods.Count){continue}
  $ic=[Drawing.Bitmap]::new($m.icon)
  for($yy=0;$yy -lt 15;$yy++){for($xx=0;$xx -lt 15;$xx++){
   $p=$ic.GetPixel([int][math]::Floor($xx*$ic.Width/15),[int][math]::Floor($yy*$ic.Height/15))
   $icons.WriteByte($p.B);$icons.WriteByte($p.G);$icons.WriteByte($p.R);$icons.WriteByte($p.A)
  }}
  $ic.Dispose()
 }

 $g.FillRectangle($ink,0,187,960,11)
 if($pages -le 27){
  for($j=0;$j -lt $pages;$j++){
   $x=[int](480+($j-($pages-1)/2)*14)
   $brush=if($j -eq $pg){$oro}else{$muted}
   $g.FillPolygon($brush,[Drawing.Point[]]@((Point50 ($x-5) 192),(Point50 $x 188),(Point50 ($x+5) 192),(Point50 $x 196)))
  }
 }else{$g.DrawString("$($pg+1) / $pages",$small,$oro,[Drawing.RectangleF]::new(400,186,160,12),$fmt)}
 $fg.Dispose();$focus.Save((Join-Path $Output "focus$pg.bmp"),[Drawing.Imaging.ImageFormat]::Bmp);$focus.Dispose()
 $dg.Dispose();$duel.Save((Join-Path $Output "duel$pg.bmp"),[Drawing.Imaging.ImageFormat]::Bmp);$duel.Dispose()
 $ag.Dispose();$atlas.Save((Join-Path $Output "cpu$pg.bmp"),[Drawing.Imaging.ImageFormat]::Bmp);$atlas.Dispose()
 $g.Dispose();$bmp.Save((Join-Path $Output "page$pg.bmp"),[Drawing.Imaging.ImageFormat]::Bmp);$bmp.Dispose()
}
[IO.File]::WriteAllBytes((Join-Path $Output 'icons50.bin'),$icons.ToArray())

$rg.Dispose()
$bits=$refs.LockBits([Drawing.Rectangle]::new(0,0,102,$refs.Height),'ReadOnly','Format32bppArgb')
try{
 $buf=[byte[]]::new($bits.Stride*$refs.Height)
 [Runtime.InteropServices.Marshal]::Copy($bits.Scan0,$buf,0,$buf.Length)
 [IO.File]::WriteAllBytes((Join-Path $Output 'outfits.bin'),$buf)
}finally{$refs.UnlockBits($bits);$refs.Dispose()}
