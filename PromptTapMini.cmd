@echo off
chcp 65001 >nul
cd /d "%~dp0" || exit /b
set "z=%~f0"
md prompts 2>nul
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -STA -Command "$ErrorActionPreference='Stop';$f=@(dir prompts\*.txt -File|sort LastWriteTime -Descending);$i=0;$r=@('＋ 收藏剪贴板','快捷键 Ctrl+Alt+J';$f|foreach{[IO.File]::ReadAllText($_.FullName) -creplace '^#!PT1\t(-|P?T|P)\t.*?\t.*?\r?\n'})|foreach{[pscustomobject]@{ID=$i;提示词=$_};$i++}|Out-GridView -Title 'PromptTap · 复制原文' -OutputMode Single;if(!$r){exit};$n=$r.ID;if(!$n){$t=Get-Clipboard -Raw;if($t -and $t.Trim()){[IO.File]::WriteAllText((pwd).Path+'\prompts\'+[guid]::NewGuid()+'.txt',$t)}}elseif($n -eq 1){$w=New-Object -ComObject WScript.Shell;$p=$w.SpecialFolders('Desktop')+'\PromptTapMini.lnk';if(!(Test-Path -LiteralPath $p)){$l=$w.CreateShortcut($p);$l.TargetPath=$env:z;$l.Hotkey='CTRL+ALT+J';$l.WindowStyle=7;$l.Save()}}else{Set-Clipboard -Value $r.提示词;$f[$n-2].LastWriteTime=Get-Date}"
