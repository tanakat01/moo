/*
* moo.java
*/

import java.awt.*;
import java.applet.*;

public class mooapri extends Frame{ 
 static String
  mooprods[]={"4B","3B","2B2C","2B1C","2B","1B3C","1B2C","1B1C",
              "1B","4C","3C","2C","1C","0C"}; 
 static int trans[]={0,4,1,5,6,2,7,11,10,3,8,12,13,9};
 static mootable mt=new mootable();
 int turn,cur;
 TextArea text=new TextArea();
 
  public static void main(String[] args){
    new mooapri();
  }
  public mooapri(){
    int i;
    setLayout(new FlowLayout(FlowLayout.CENTER,3,5)); 
    add(new Button("New Game"));
    for(i=0;i<14;i++){ 
      add(new Button(mooprods[i])); 
    } 
    add(text);
    turn=0;
  } 
 public boolean action(Event ev,Object arg){
   int i,newcur;
   String istr;
   if(ev.target instanceof Button){
     String label=(String)arg;
     if(label.equals("New Game")){
       cur= -1;
       turn=1;
       text.setText("");
       istr=Integer.toString(mt.get(-cur-1,0));
       if(istr.length()==3)istr="0"+istr;
       text.appendText(Integer.toString(turn)+" : "+
		       istr+" -> ");
     }
     if(turn==0){
       //       showStatus("Game is not started");
     }
     else{
       for(i=0;i<14;i++){
	 if(label.equals(mooprods[i])){
	   text.appendText(mooprods[i]+"\n");
	   if(i==0){
	     text.appendText("I successed ("+Integer.toString(turn)+
			     " queries)\n");
	     turn=0;
	     return true;
	   }
	   if((newcur=mt.get(-cur-1,trans[i]+1))==0){
	     text.appendText("No number is left\n");
	     turn=0;
	     return true;
	   }
	   cur=newcur;
	   if(cur>0){
	     istr=Integer.toString(cur);
	     if(istr.length()==3)istr="0"+istr;
	     text.appendText("Your Number is "+istr+" ("+
			     Integer.toString(turn+1)+" queries)\n");
	     turn=0;
	     return true;
	   }
	   istr=Integer.toString(mt.get(-cur-1,0));
	   if(istr.length()==3)istr="0"+istr;
	   text.appendText(Integer.toString(++turn)+" : "+
			   istr+" -> ");
	   return true;
	 }
       }
     }
   }
   return true;
 }
}
